#!/usr/bin/env python3
"""soak.py: many full matches of pes_match, one after another, nobody watching; what stopped each, and what happened in it.

  soak.py --program build/apps/pes_match --state DIR --out DIR --until 11:28 [--cores 2,3] [--seed 1] [--runs N]
  soak.py --program ... --state DIR --out DIR --until 11:28 --again 17 23      the same matches once more
  soak.py --out DIR --report

DIR/results.jsonl gets one line a run. Run number N of a seed is always the same match: teams, PES's seed and the coach's orders come from both numbers,
and the orders are given at fixed frames (PES_COACH_PLAY). A run cut off by --until does not count and is played again by the next call.
The state is one without a match (pes_match --teams ends with 3 for it). PES21_ROOT is read from the environment.
"""
import argparse
import collections
import contextlib
import datetime
import json
import os
import random
import re
import resource
import select
import shutil
import signal
import struct
import subprocess
import sys
import threading
import time

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NO_MATCH = 3  # pes_match --teams: the state holds no match
NICE = 19
UNTIL_MOST_H = 3  # --until further away than this is a mistake: the time is past
SPACE_LEAST = 4 << 30  # bytes free on /tmp and for the results
SILENCE_S = 240  # no frame for so long: pes_match itself ends a frame that loops after 20 s, and a match loads in well under this
STILL_FRAMES = 20_000  # clock, period and score unchanged for so long: play hangs (the longest shoot-out seen took 11,358)
AFTER_FRAMES = 6_000  # so long after full time, or in PES's state 0x11 once a period is over: the match waits to be left (a goal's replay takes about 1,000)

# PES's numbers (docs/ports/pes-port-LayerBuild.md, "To the final whistle"; src/pes/match_frame.hpp)
OWNER_REPLAY, OWNER_SHOOT_OUT = 0x11, 0x14
FIRST_HALF, SECOND_HALF, EXTRA_TIME, SHOOT_OUT, FULL_TIME = 1, 3, (5, 6, 7), 9, 10
ON_PITCH = 11
# The referee's words in the running match, between two frames: MatchInfo as pes_match finds it (kGameMatchInfo there), its fields from docs/re/pes-re-A5Judge.md.
GAME_SLOT, MATCH_INFO, INFO_BLOCK, BLOCK_HEAD = 0x1436F3DC8, 0x268, 0x10, 8
FOUL = {"restart": 0x1554, "kind": 0x1588, "card": 0x158C, "fouler": 0x1590, "victim": 0x1594, "advantage": 0x15A4}  # kind: 1 offside, 2 direct, 3 indirect
PENALTY = 6  # of "restart"
MINUTES = (5, 6, 7, 8, 9, 10)  # the menu's (0x14267A5E0) go on to 15, 20, 25 and 30: the same play, longer
SCREENS, LABELS = 4, 48
CLOCK_MINUTE = 3600  # of hud.clock
ALIKE_MARKS = 3  # two matches with the ball at one place, to the centimetre, at so many minutes in a row are one match

# What is read of a frame: name, struct format. The compiler says where it lies.
FIELDS = {
    "magic": "I", "number": "I", "stadium": "I", "hud.period": "I", "hud.clock": "f", "hud.is_over": "B", "hud.score": "2B", "hud.cards": "2B",
    "debug.owner_state": "B", "debug.owner_step": "B", "debug.waiting": "I", "debug.scene_file": "64s", "debug.lacking_file": "96s",
    "popups.screens": "i", "ball": "3f",
}


def layout(out):
    """The offsets of FIELDS and of the arrays below, from the header pes_match is built from."""
    names = [*FIELDS, "popups.screen", "coach"]
    code = ['#include <cstddef>', '#include <cstdio>', '#include "pes/match_frame.hpp"', "using namespace pes;", "int main() {", '  std::printf("{");']
    code += ['  std::printf("\\"%s\\": %%zu, ", offsetof(MatchFrame, %s));' % (n, n) for n in names]
    extra = {"size": "sizeof(MatchFrame)", "value": "kMatchFrameMagic", "screen": "sizeof(PopupScreen)", "labels": "offsetof(PopupScreen, labels)",
             "label": "offsetof(PopupScreen, label)", "label_size": "sizeof(PopupLabel)", "label_text": "offsetof(PopupLabel, label)",
             "side": "sizeof(MatchCoach)", "men": "offsetof(MatchCoach, men)", "man": "offsetof(MatchCoach, man)", "man_size": "sizeof(CoachMan)",
             "man_id": "offsetof(CoachMan, id)"}
    code += ['  std::printf("\\"%s\\": %%zu, ", size_t(%s));' % (k, v) for k, v in extra.items()]
    code += ['  std::printf("\\"end\\": 0}");', "}"]
    source, program = os.path.join(out, "layout.cpp"), os.path.join(out, "layout")
    with open(source, "w") as f:
        f.write("\n".join(code) + "\n")
    subprocess.run(["g++", "-std=c++20", "-w", "-I" + os.path.join(REPO, "src"), source, "-o", program], check=True)
    return json.loads(subprocess.run([program], check=True, capture_output=True, text=True).stdout)


def text(raw):
    return raw.split(b"\0", 1)[0].decode("utf-8", "replace")


class Memory:
    """Reads a running program's memory. To be asked first after a frame has come: pes_match starts itself anew at its beginning, and a file opened
    before that shows the memory it had."""

    def __init__(self, pid):
        self.pid, self.file = pid, None

    def __call__(self, address, form):
        self.file = self.file or open("/proc/%d/mem" % self.pid, "rb", 0)
        return struct.unpack("<" + form, os.pread(self.file.fileno(), struct.calcsize(form), address))[0]


class Watch:
    """What happens in one match, from its frames."""

    def __init__(self, at, memory):
        self.at, self.memory = at, memory  # memory(address, format): of the running program, at most a frame ahead of the one just read
        self.fouls, self.foul = [], None
        self.frames = self.first = self.last = 0
        self.now = {}
        self.periods, self.scenes, self.lacking = [], set(), set()
        self.goals, self.taken_back, self.changes = [], 0, [0, 0]
        self.popups, self.labels = collections.Counter(), collections.Counter()
        self.shoot_out = False
        self.up, self.seen_labels, self.on_pitch = set(), {}, [None, None]
        self.ball_marks, self.minute = [], 0  # where the ball is as each minute of the first half begins
        self.score, self.moved, self.since_moved, self.in_replay, self.ended = (0, 0), None, 0, 0, 0

    def take(self, frame):
        raw = {n: struct.unpack_from("<" + f, frame, self.at[n]) for n, f in FIELDS.items()}
        now = self.now = {n: v if len(v) > 1 else v[0] for n, v in raw.items()}
        if now["magic"] != self.at["value"]:
            raise ValueError("the program was built from another match_frame.hpp")
        self.frames += 1
        self.first, self.last = self.first or now["number"], now["number"]
        period, state, score = now["hud.period"], now["debug.owner_state"], now["hud.score"]
        if period and period not in self.periods:
            self.periods.append(period)
        self.shoot_out |= state == OWNER_SHOOT_OUT or period == SHOOT_OUT
        if score != self.score:
            for side in (0, 1):
                if score[side] > self.score[side]:
                    self.goals.append({"side": side + 1, "period": period, "minute": int(now["hud.clock"] / 3600), "frame": now["number"]})
                elif score[side] < self.score[side]:
                    self.taken_back += 1
            self.score = score
        for name, into in (("debug.scene_file", self.scenes), ("debug.lacking_file", self.lacking)):
            if now[name][0]:
                into.add(text(now[name]))
        if period == FIRST_HALF and (minute := int(now["hud.clock"] / CLOCK_MINUTE)) > self.minute:
            self.minute = minute
            self.ball_marks.append([minute, *(round(v, 2) for v in now["ball"])])
        self.read_foul()
        self.read_popups(frame, now["popups.screens"])
        self.read_changes(frame)
        moved = (period, int(now["hud.clock"] / 60), score)
        self.since_moved = self.since_moved + 1 if moved == self.moved else 0
        self.moved = moved
        self.in_replay = self.in_replay + 1 if state == OWNER_REPLAY else 0
        self.ended = self.ended + 1 if period == FULL_TIME else 0

    def read_foul(self):
        try:
            at = GAME_SLOT
            for step in (0, MATCH_INFO, INFO_BLOCK):
                at = self.memory(at + step if step else at, "Q")
                if not at:
                    return
            foul = {name: self.memory(at + BLOCK_HEAD + field, "i") for name, field in FOUL.items()}
        except (OSError, struct.error):  # the match is being made or taken down, or the program has just ended
            return
        if foul != self.foul and foul["kind"] and (self.foul is None or foul["kind"] != self.foul["kind"] or foul["advantage"] != self.foul["advantage"]
                                                   or foul["fouler"] != self.foul["fouler"]):
            self.fouls.append({"frame": self.now["number"], "period": self.now["hud.period"], **foul})
        self.foul = foul

    def read_popups(self, frame, screens):
        at, up = self.at, set()
        for i in range(min(screens, SCREENS)):
            screen = at["popups.screen"] + at["screen"] * i
            movie = text(frame[screen:screen + 32])
            count = min(struct.unpack_from("<I", frame, screen + at["labels"])[0], LABELS)
            up.add(movie)
            if movie not in self.up:
                self.popups[movie] += 1
                self.seen_labels[movie] = (0, set())
            before, seen = self.seen_labels[movie]
            if movie != "game2d_card" or count == before:
                continue
            for k in range(count):  # which card, or an injury: only the labels say
                label = screen + at["label"] + at["label_size"] * k + at["label_text"]
                word = text(frame[label:label + 36])
                if word not in seen:
                    seen.add(word)
                    self.labels[word] += 1
            self.seen_labels[movie] = (count, seen)
        self.up = up

    def read_changes(self, frame):
        at = self.at
        for side in (0, 1):
            coach = at["coach"] + at["side"] * side
            if frame[coach + at["men"]] < ON_PITCH:
                continue
            men = {struct.unpack_from("<I", frame, coach + at["man"] + at["man_size"] * i + at["man_id"])[0] for i in range(ON_PITCH)}
            if self.on_pitch[side] is not None:
                self.changes[side] += len(men - self.on_pitch[side])
            self.on_pitch[side] = men

    def over(self):
        """PES has nothing more to do but wait for somebody to leave."""
        played = self.now["hud.period"] == SHOOT_OUT or (self.now["hud.period"] >= SECOND_HALF and self.now["hud.is_over"])
        return self.ended >= AFTER_FRAMES or (self.in_replay >= AFTER_FRAMES and played)

    def still(self):
        return self.since_moved >= STILL_FRAMES

    def result(self):
        now = self.now
        return {
            "frames": self.frames, "first": self.first, "last": self.last, "score": list(self.score), "goals": self.goals, "taken_back": self.taken_back,
            "periods": self.periods, "extra_time": any(p in EXTRA_TIME for p in self.periods), "shoot_out": self.shoot_out,
            "sent_off": list(now.get("hud.cards", (0, 0))), "cards_and_injuries": dict(self.labels), "changes": self.changes,
            "fouls": self.fouls, "ball_marks": self.ball_marks, "popups": dict(self.popups), "scenes": sorted(self.scenes),
            "lacking_files": sorted(self.lacking), "stadium": now.get("stadium"),
            "at_the_end": {k: now.get(k) for k in ("hud.period", "hud.clock", "hud.is_over", "debug.owner_state", "debug.owner_step", "debug.waiting")},
        }


def orders(rng, first):
    """The coach's: the entrance is skipped, then a few at random frames of the match."""
    lines = [(first + 1, "skip")]
    for _ in range(rng.randint(4, 14)):
        side = rng.choice((1, 2))
        what = rng.choice(("change",) * 4 + ("level", "level", "line", "tactic", "plan", "slider", "style", "instruction"))
        if what == "change":
            order = "change #%d #%d" % (rng.randrange(ON_PITCH), rng.randrange(ON_PITCH, ON_PITCH + 7))
        elif what in ("level", "line"):
            order = "%s %s" % (what, rng.choice(("up", "down")))
        elif what == "tactic":
            order = "tactic %d" % rng.randint(1, 4)
        elif what == "plan":
            order = "plan %d" % rng.randint(1, 3)
        elif what == "slider":
            order = "slider %s %d" % (rng.choice(("support", "line", "compactness")), rng.randint(1, 10))
        elif what == "style":
            order = "style %s %d" % (rng.choice(("attack", "build-up", "area", "positioning", "defence", "containment", "pressure")), rng.randint(0, 1))
        else:  # those that need no man named (docs/re/pes-re-tactics.md 6.2)
            order = "instruction %d %d" % (rng.randint(1, 4), rng.choice((0, 1, 2, 3, 4, 5, 6, 7, 9, 11, 12, 13, 16)))
        lines.append((first + rng.randint(2_000, 48_000), "%d %s" % (side, order)))
    return sorted(lines)


def why_stopped(code, lines):
    """What pes_match said last, as one short word and the address or signal."""
    tail = "\n".join(lines[-40:])
    if found := re.findall(r"untranslated \((0x[0-9a-fA-F]+)\)", tail):
        return "untranslated " + found[-1]
    if found := re.findall(r"frame (\d+): (.+? at \S+)", tail):
        return "frame %s: %s" % found[-1]
    if code < 0:
        return signal.Signals(-code).name
    said = [line for line in lines if line.startswith("pes_match:")]
    return "exit %d: %s" % (code, said[-1][len("pes_match: "):] if said else "nothing said")


class Soak:
    def __init__(self, args):
        self.args = args
        self.at = layout(args.out)
        self.stop = threading.Event()
        self.why = ""
        self.lock = threading.Lock()
        self.results = os.path.join(args.out, "results.jsonl")
        self.teams = self.read_teams()
        with open(os.path.join(args.state, "start.txt")) as f:
            self.first = next((int(line.split()[1], 16) for line in f if line.startswith("frame ")), 0)
        self.commit = subprocess.run(["git", "-C", REPO, "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()

    def read_teams(self):
        listed = subprocess.run([self.args.program, self.args.state, self.args.exe, "--teams"], capture_output=True, text=True, errors="replace")
        if listed.returncode != NO_MATCH:
            raise SystemExit("soak: %s is no state without a match (pes_match --teams ended with %d)" % (self.args.state, listed.returncode))
        teams = {}
        for line in listed.stdout.splitlines():
            number, _, name = line.partition("\t")
            if number.isdigit() and int(number):
                teams[int(number)] = name
        if self.args.teams:
            teams = {n: teams[n] for n in self.args.teams}
        return teams

    def plan(self, number):
        rng = random.Random("%d %d" % (self.args.seed, number))
        home, away = rng.sample(sorted(self.teams), 2)
        plan = {"run": number, "of_seed": self.args.seed, "home": home, "away": away, "names": [self.teams[home], self.teams[away]],
                "seed": rng.randrange(1 << 31), "orders": orders(rng, self.first), "settings": {}}
        if self.args.settings:  # what PES's menus let a player choose
            plan["settings"] = {"minutes": rng.choice(MINUTES), "extra-time": rng.randint(0, 1), "shoot-out": rng.randint(0, 1), "night": rng.randint(0, 1),
                                "weather": rng.randint(0, 2), "home-kit": rng.randint(0, 2), "away-kit": rng.randint(0, 2)}
            if self.args.stadiums:
                plan["settings"]["stadium"] = rng.choice(self.args.stadiums)
        for wish in self.args.set:
            name, _, value = wish.partition("=")
            plan["settings"][name] = int(value)
        return plan

    def play(self, number, core):
        plan = self.plan(number)
        base = os.path.join(self.args.out, "%d-%05d" % (self.args.seed, number))
        with open(base + ".orders", "w") as f:
            f.writelines("%d %s\n" % line for line in plan["orders"])
        command = [self.args.program, self.args.state, self.args.exe, self.args.root, "--home", str(plan["home"]), "--away", str(plan["away"]), "--seed",
                   str(plan["seed"]), "--one-match"]
        for name, value in plan["settings"].items():
            command += ["--" + name, str(value)]
        began, ended, left = time.monotonic(), None, False
        frame, have = bytearray(self.at["size"]), 0
        view = memoryview(frame)
        with open(base + ".err", "wb") as err:
            run = subprocess.Popen((["taskset", "-c", core] if core else []) + command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=err, bufsize=0,
                                   env={**os.environ, "PES_COACH_PLAY": base + ".orders"})
            watch = Watch(self.at, Memory(run.pid))
            heard = time.monotonic()
            while True:
                if self.stop.is_set():
                    ended = "cut: " + self.why
                    break
                if time.monotonic() - heard > SILENCE_S:
                    ended = "hangs: no frame for %d s%s" % (SILENCE_S, ", leaving" if left else "")
                    break
                if not select.select([run.stdout], [], [], 1)[0]:
                    if run.poll() is None:
                        continue
                got = run.stdout.readinto(view[have:])
                if not got:
                    break
                heard, have = time.monotonic(), have + got
                if have < len(frame):
                    continue
                have = 0
                watch.take(frame)
                if left:
                    continue
                if watch.over():
                    left = True
                    with contextlib.suppress(BrokenPipeError):  # it just stopped: the next read says so
                        run.stdin.write(b"leave\n")
                elif watch.still():
                    ended = "hangs: nothing moves for %d frames" % STILL_FRAMES
                    break
            if ended:
                run.kill()
            code = run.wait()
            run.stdin.close()
            run.stdout.close()
        with open(base + ".err", errors="replace") as f:
            said = f.read().splitlines()
        if not ended:
            ended = "whistle and leave" if code == 0 and (left or watch.ended) else why_stopped(code, said)
        good = ended == "whistle and leave" or ended.startswith("cut")
        if good:
            os.remove(base + ".err")
            os.remove(base + ".orders")
        took = time.monotonic() - began
        return {**{k: v for k, v in plan.items() if k != "orders"}, "orders": len(plan["orders"]) - 1, "commit": self.commit, "note": self.args.note, "ended": ended,
                "seconds": round(took), "fps": round(watch.frames / took), **watch.result()}

    def work(self, core, numbers):
        while not self.stop.is_set():
            with self.lock:
                number = next(numbers, None)
            if number is None:
                return
            try:
                result = self.play(number, core)
            except Exception as wrong:  # the runner's own fault stops all of it, not one core silently
                self.end("the runner: %r" % wrong)
                raise
            with self.lock:
                with open(self.results, "a") as f:
                    f.write(json.dumps(result, ensure_ascii=False) + "\n")
                print("%5d  %5d-%-5d  %d:%d  %6d frames  %4d s  %s" % (number, result["home"], result["away"], *result["score"], result["frames"],
                                                                     result["seconds"], result["ended"]), flush=True)

    def end(self, why):
        self.why = self.why or why
        self.stop.set()

    def run(self):
        done = {r["run"] for r in read(self.results) if r["of_seed"] == self.args.seed and not r["ended"].startswith("cut")}
        todo = iter(self.args.again or [n for n in range(self.args.runs) if n not in done])
        for sig in (signal.SIGINT, signal.SIGTERM):
            signal.signal(sig, lambda *_: self.end("stopped by hand"))
        workers = [threading.Thread(target=self.work, args=(core, todo)) for core in self.args.cores]
        for worker in workers:
            worker.start()
        while any(worker.is_alive() for worker in workers):
            if datetime.datetime.now() >= self.args.until:
                self.end("time")
            for place in ("/tmp", self.args.out):
                if shutil.disk_usage(place).free < SPACE_LEAST:
                    self.end("little space left on " + place)
            time.sleep(1)
        if self.why:
            print("ended: " + self.why)


def read(path):
    if not os.path.exists(path):
        return []
    with open(path) as f:
        return [json.loads(line) for line in f]


def alike(runs):
    """The pairs of runs that played the same match for a while, whoever played it."""
    seen, pairs = {}, set()
    for r in runs:
        marks = [tuple(m) for m in r.get("ball_marks", ())]
        for i in range(len(marks) - ALIKE_MARKS + 1):
            other = seen.setdefault(tuple(marks[i:i + ALIKE_MARKS]), r["run"])
            if other != r["run"]:
                pairs.add((other, r["run"]))
    return sorted(pairs)


def changes(run):
    """Of each side; older results hold only the sum of both."""
    return run["changes"] if isinstance(run["changes"], list) else [run["changes"]]


def report(out):
    runs = [r for r in read(os.path.join(out, "results.jsonl")) if not r["ended"].startswith("cut")]
    good = [r for r in runs if r["ended"] == "whistle and leave"]
    row = 0
    for r in reversed(runs):
        if r["ended"] != "whistle and leave":
            break
        row += 1
    labels, popups, scenes = collections.Counter(), collections.Counter(), set()
    for r in good:
        labels.update(r["cards_and_injuries"])
        scenes.update(r["scenes"])
        popups.update(r["popups"])
    print("%d runs, %d ended by themselves, the last %d in a row, %d teams, %d frames" %
          (len(runs), len(good), row, len({t for r in good for t in (r["home"], r["away"])}), sum(r["frames"] for r in good)))
    print("matches alike:", ", ".join("%d and %d" % p for p in alike(good)) or "none")
    count = lambda key: sum(1 for r in good if r[key])
    print("goals %d in %d matches, taken back %d; extra time %d, shoot-out %d, somebody sent off %d, changes %d" %
          (sum(len(r["goals"]) for r in good), count("goals"), sum(r["taken_back"] for r in good), count("extra_time"), count("shoot_out"),
           sum(1 for r in good if any(r["sent_off"])), sum(sum(changes(r)) for r in good)))
    sides = [n for r in good if isinstance(r["changes"], list) for n in r["changes"]]
    print("changes a side:", ", ".join("%d: %d" % pair for pair in sorted(collections.Counter(sides).items())) or "not known")
    fouls = collections.Counter({1: "offside", 2: "direct", 3: "indirect"}.get(f["kind"], str(f["kind"])) for r in good for f in r.get("fouls", ()))
    print("fouls:", dict(fouls) or "none", "of them penalties", sum(f["restart"] == PENALTY for r in good for f in r.get("fouls", ())))
    print("card and injury labels:", dict(labels) or "none")
    print("different scenes: %d" % len(scenes))
    print("popups:", dict(popups) or "none")
    print("stadiums:", sorted({r["stadium"] for r in good if r["stadium"] is not None}))
    for ended, n in collections.Counter(re.sub(r"^frame \d+: ", "", r["ended"]) for r in runs if r not in good).most_common():
        print("%4d x %s   (runs %s)" % (n, ended, ", ".join(str(r["run"]) for r in runs if r["ended"].endswith(ended))))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", required=True, help="results, and the orders and stderr of the runs that failed")
    ap.add_argument("--report", action="store_true", help="only add up what the results say")
    ap.add_argument("--program", help="pes_match, a release build")
    ap.add_argument("--state", help="a state without a match")
    ap.add_argument("--until", help="HH:MM: everything stops then")
    ap.add_argument("--cores", default=",", help="one run at a time on each, by number; the default is two runs anywhere")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--runs", type=int, default=1000)
    ap.add_argument("--settings", action="store_true", help="draw length, extra time, shoot-out, night, weather and kits too")
    ap.add_argument("--stadiums", type=int, nargs="+", metavar="N", help="with --settings: the stadiums to draw from; else the state's")
    ap.add_argument("--teams", type=int, nargs="+", metavar="N", help="the teams to draw from; else all of the state's, of which many may share one squad")
    ap.add_argument("--set", action="append", default=[], metavar="NAME=N", help="one setting for every run, as pes_match names it: extra-time=1")
    ap.add_argument("--note", default="", help="kept with every result: which layer the program was linked with")
    ap.add_argument("--again", type=int, nargs="+", metavar="N", help="these runs, done or not")
    args = ap.parse_args()
    if args.report:
        return report(args.out)
    args.root = os.environ.get("PES21_ROOT")
    args.exe = args.root and os.path.join(args.root, "PES2021.exe")
    if not (args.program and args.state and args.until and args.exe and args.root):
        ap.error("--program, --state, --until, and PES21_ROOT in the environment are needed")
    hour, minute = map(int, args.until.split(":"))
    now = datetime.datetime.now()
    args.until = now.replace(hour=hour, minute=minute, second=0, microsecond=0)
    if args.until <= now:
        args.until += datetime.timedelta(days=1)
    if args.until - now > datetime.timedelta(hours=UNTIL_MOST_H):
        ap.error("--until is past, or more than %d hours away" % UNTIL_MOST_H)
    args.cores = args.cores.split(",")
    os.makedirs(args.out, exist_ok=True)
    os.nice(NICE - os.nice(0))
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))  # a stop is named on stderr; the memory of one run is gigabytes
    Soak(args).run()


if __name__ == "__main__":
    sys.exit(main())
