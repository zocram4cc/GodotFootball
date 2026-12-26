#!/usr/bin/env python3
"""seedtest.py PROGRAM STATE OUT [LAST]: which of teams, seed and weather changes a match loaded from STATE (one without a match)? Two runs at a time, each
to frame LAST (6500); OUT takes the little it writes.
Prints the generators' start values, what differs between the squads, and for each pair of runs the first frame where men and ball differ.
PES21_ROOT is read from the environment."""
import concurrent.futures
import json
import os
import struct
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if len(sys.argv) < 4:
    raise SystemExit(__doc__)
PROGRAM, STATE, OUT = sys.argv[1:4]
LAST = int(sys.argv[4]) if len(sys.argv) > 4 else 6500
# name: home, away, seed, further options
RUNS = {
    "cup_s1": (851, 872, 1, []), "cup_s2": (851, 872, 2, []),            # same teams, two seeds
    "cup2_s1": (775, 832, 1, []),                                        # two pairs of cup teams, one seed
    "board_s1": (757, 721, 1, []), "board_s2": (757, 721, 2, []),        # the same with teams that have squads of their own
    "board2_s1": (745, 759, 1, []),
    "cup_s1_again": (851, 872, 1, []),                                   # nothing changed: must not differ at all
    "cup_s1_rain": (851, 872, 1, ["--weather", "1"]),
}
PAIRS = [("cup_s1", "cup_s1_again", "nothing"), ("cup_s1", "cup_s2", "seed, cup teams"), ("board_s1", "board_s2", "seed, board teams"),
         ("cup_s1", "cup2_s1", "teams, both cup"), ("board_s1", "board2_s1", "teams, both boards"), ("cup_s1", "board_s1", "teams, cup against board"),
         ("cup_s1", "cup_s1_rain", "weather")]
PLAYERS, PLAYER_RANDOM = 0x1436F3FC0, 0x32D0 + 8 + 2 * 4  # match::Player by place; the third number of his own generator (docs/re/pes-re-rng.md)
GLOBAL_RANDOM, DATABASE = 0x1437066A8, 0x143705E10
MATCH_DATA, MEN, MAN_BYTES, SQUAD = 0x50, 0x35960 + 0x1308, 0x188, 40  # the men's records PES loads (docs/ports/pes-port-AnyTeams.md 1)


def layout():
    names = {"number": "offsetof(MatchFrame, number)", "ball": "offsetof(MatchFrame, ball)", "men": "offsetof(MatchFrame, men)", "man": "sizeof(MatchMan)",
             "place": "offsetof(MatchMan, position)", "period": "offsetof(MatchFrame, hud) + offsetof(MatchHud, period)", "size": "sizeof(MatchFrame)"}
    code = '#include <cstddef>\n#include <cstdio>\n#include "pes/match_frame.hpp"\nusing namespace pes;\nint main() { std::printf("{");\n'
    code += "".join('std::printf("\\"%s\\": %%zu, ", size_t(%s));\n' % item for item in names.items()) + 'std::printf("\\"end\\": 0}"); }\n'
    with open(OUT + "/layout.cpp", "w") as f:
        f.write(code)
    subprocess.run(["g++", "-std=c++20", "-w", "-I" + REPO + "/src", OUT + "/layout.cpp", "-o", OUT + "/layout"], check=True)
    return json.loads(subprocess.run([OUT + "/layout"], check=True, capture_output=True, text=True).stdout)


def play(name, at):
    home, away, seed, more = RUNS[name]
    command = ["nice", "-n", "39", PROGRAM, STATE, os.environ["PES21_ROOT"] + "/PES2021.exe", os.environ["PES21_ROOT"], "--home", str(home), "--away", str(away), "--seed", str(seed),
               "--minutes", "5", "--extra-time", "0", "--shoot-out", "0", *more]
    track, seen = {}, {}
    with open(OUT + "/" + name + ".err", "w") as err:
        run = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=err, stdin=subprocess.DEVNULL, env={**os.environ, "PES_COACH_PLAY": OUT + "/orders"})
        memory, last_players = None, None
        while True:
            frame = run.stdout.read(at["size"])
            if len(frame) < at["size"]:
                break
            number, period = (struct.unpack_from("<I", frame, at[k])[0] for k in ("number", "period"))
            memory = memory or open("/proc/%d/mem" % run.pid, "rb", 0)  # only after a frame: the program starts itself anew at its beginning

            def word(address, form):
                return struct.unpack("<" + form, os.pread(memory.fileno(), struct.calcsize(form), address))

            if not seen.get("men"):
                try:
                    men = word(DATABASE, "Q")[0]
                    men = word(men + MATCH_DATA, "Q")[0] + MEN
                    seen["men"] = [os.pread(memory.fileno(), MAN_BYTES, men + MAN_BYTES * (SQUAD * side + i)) for side in (0, 1) for i in range(11)]
                    seen["global"] = word(word(GLOBAL_RANDOM, "Q")[0], "4I")
                except (OSError, struct.error):
                    pass
            if not seen.get("players"):  # as they stand when the program shows its first frame with men who have one
                try:
                    players = [word(p + PLAYER_RANDOM, "I")[0] for p in word(PLAYERS, "22Q") if p]
                    if len(players) == 22 and any(players):
                        seen["players"], seen["players_at"] = players, number
                except (OSError, struct.error):
                    pass
            if period and "kick_off" not in seen:
                seen["kick_off"] = number
            track[number] = (frame[at["ball"]:at["ball"] + 12],
                             b"".join(frame[at["men"] + k * at["man"] + at["place"]:][:12] for k in range(22)))
            if number >= LAST:
                break
        run.kill()
        run.wait()
    return name, track, seen


def first(a, b, part, least):
    """The first frame both runs have in which a number of that part differs by more than `least` metres."""
    for number in sorted(a.keys() & b.keys()):
        x, y = a[number][part], b[number][part]
        if x != y and max(abs(p - q) for p, q in zip(struct.unpack("<%df" % (len(x) // 4), x), struct.unpack("<%df" % (len(y) // 4), y))) > least:
            return number
    return None


os.makedirs(OUT, exist_ok=True)
with open(STATE + "/start.txt") as f:
    begins = next(int(line.split()[1], 16) for line in f if line.startswith("frame "))
with open(OUT + "/orders", "w") as f:
    f.write("%d skip\n" % (begins + 1))
where = layout()
with concurrent.futures.ThreadPoolExecutor(2) as pool:
    got = {name: (track, seen) for name, track, seen in pool.map(lambda n: play(n, where), RUNS)}
for name, (track, seen) in got.items():
    print("%-13s to %s, kick-off %s, players' generators at %s: %s, global %s" % (name, max(track, default=None), seen.get("kick_off"), seen.get("players_at"),
          seen.get("players", [])[:3], seen.get("global")))
print()
for x, y, what in PAIRS:
    a, b = got[x][0], got[y][0]
    print("%-26s men differ from %s, by 1 cm from %s; ball differs from %s, by 1 cm from %s" % (
        what, first(a, b, 1, 0), first(a, b, 1, 0.01), first(a, b, 0, 0), first(a, b, 0, 0.01)))
print()
for x, y in (("cup_s1", "cup2_s1"), ("board_s1", "board2_s1"), ("cup_s1", "board_s1")):
    a, b = got[x][1].get("men"), got[y][1].get("men")
    if a and b:
        print("records of the 22 men, %s against %s: bytes that differ (name and key among them): %s" % (
            x, y, sorted({"%x" % i for p, q in zip(a, b) for i in range(MAN_BYTES) if p[i] != q[i]}, key=lambda h: int(h, 16))))
