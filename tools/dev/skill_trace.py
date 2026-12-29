# TRACE_OUT=out.txt gdb -batch -nx -x tools/dev/skill_trace.py --args pes_match ...: counts what reaches the skill places of docs/re/pes-re-skill-triggers.md
# Each output line: hits, function, what it was asked with or what it answered ("from" is the PES call that asked). TRACE_ERR takes the program's own messages.
import collections
import os

import gdb

COUNTS = collections.Counter()
RAX, RCX, RDX, RSP, R8, R9 = 0, 1, 2, 4, 8, 9  # places in PesState::gpr, its first member
READER_HITS = 1000  # a reader's own breakpoint is taken out after this many: some run for every man on every tick

# Functions that answer "has he skill k": the register that holds k.
ASKS = {"1406EAD40": RDX, "14063E960": R8, "140A64230": RDX}
# The computer's trick thoughts: how often each was asked and how often it said yes.
THOUGHTS = ("14212D180", "14212C2C0", "14212C670", "14212CC20", "142130EE0")
READERS = """
1404FEDC0 1405027A0 140512CD0 140522970 1405242A0 140528380 14053C150 14053C250 14053C3D0 14053C510 14053FEF0 1405ACD90 1405C0630 1405C0B90
140606CD0 140628400 140633940 140644210 14064B630 140651430 140698D10 1406B4000 1406D9540 1406DDBF0 1406E2B40 14071CDE0 14071D770 14071E6F0
1407205F0 140721800 140726C80 140727D90 1407457E0 140751FF0 1407743F0 140781B30 1407B71D0 1407BE200 1407C00F0 1407C6330 1407D29A0 1407D5EB0
1407D6910 1407D6DA0 1407D72C0 1407D81A0 1407D8A70 1407D9570 1407D9F90 1407DA3C0 1407DBE90 1407DC280 1407DC3B0 1407DFAC0 1407F0580
14080EFC0 140813C10 140814640 140816590 140816DB0 14081C640 14081CBE0 14081F790 1408217D0 140821A30 140822C10 140823010 1408238D0 140823AE0
140824010 140824550 140825610 1408262B0 1408272A0 140828A00 140828DA0 14082D2D0 14082F6A0 1408306F0 140830B50 140833CD0 1408360F0
1408371A0 1408397A0 14083CC30 1408414A0 140844CB0 1408481B0 14084D7F0 14084F990 140851580 1408525B0 1408614C0 140866B60 14092AF10 1409677C0
140975400 1409803D0 1409BB360 1409BB450 1409BB950 1409CE630 1409CF430 140A54220 14210F110 142111DB0 1421174F0 14211A800 14211AB10 14211AF20
14211B1D0 14211B460 14211BB90 14211FBF0 14211FE20 142120E60 142123750 142125140 142125C80 1421265C0 142127FF0 14212A2D0 14212BB00 14212FE70
142136330 142137460
""".split()


def read(address, size):
    return int.from_bytes(bytes(gdb.selected_inferior().read_memory(address, size)), "little")


def registers(state):
    return [read(state + 8 * i, 8) for i in range(10)]


class AtEntry(gdb.Breakpoint):
    def __init__(self, va):
        # "*": the first instruction, where the PesState is still in rdi.
        super().__init__("*'pes_fn_%s(PesState&)'" % va)
        self.va = va

    def stop(self):
        state = int(gdb.parse_and_eval("$rdi"))
        try:
            self.count(state, registers(state))
        except gdb.MemoryError:
            COUNTS[(self.va, "unreadable")] += 1
        return False


class Ask(AtEntry):
    def count(self, state, g):
        site = read(g[RSP], 8) - 5
        COUNTS[(self.va, "skill", g[ASKS[self.va]] & 0xFFFFFFFF, "from", "%x" % site)] += 1


class Answer(gdb.FinishBreakpoint):
    def __init__(self, state, key):
        super().__init__(internal=True)
        self.state, self.key = state, key

    def stop(self):
        if read(self.state + 8 * RAX, 1):
            COUNTS[self.key + ("yes",)] += 1
        return False


class Thought(AtEntry):
    def count(self, state, g):
        COUNTS[(self.va, "asked")] += 1
        Answer(state, (self.va,))


class Kick(AtEntry):
    """0x140829E80 tries one kick kind (rcx); a true answer takes it."""

    def count(self, state, g):
        kind = g[RCX] & 0xFFFFFFFF
        COUNTS[(self.va, "kind", kind, "tried")] += 1
        Answer(state, (self.va, "kind", kind))


class Command(AtEntry):
    """the feint state: the command of the order"""

    def count(self, state, g):
        COUNTS[(self.va, "command", read(g[R9] + 4, 4))] += 1


class Reached(AtEntry):
    hits = 0

    def count(self, state, g):
        self.hits += 1
        COUNTS[(self.va, "entered" if self.hits < READER_HITS else "entered %d or more" % READER_HITS)] = self.hits
        if self.hits == READER_HITS:
            gdb.post_event(lambda: setattr(self, "enabled", False))


def report():
    with open(os.environ.get("TRACE_OUT", "skill_trace.txt"), "w") as out:
        for key, hits in sorted(COUNTS.items(), key=lambda item: str(item[0])):
            out.write("%d\t%s\n" % (hits, " ".join(str(part) for part in key)))


gdb.execute("set pagination off")
gdb.execute("set breakpoint pending on")
gdb.execute("handle SIGPIPE nostop noprint pass")
for va in ASKS:
    Ask(va)
for va in THOUGHTS:
    Thought(va)
Kick("140829E80")
Command("1407DDD10")
for va in READERS:
    Reached(va)
# "run" with words of its own would forget the program's: they go behind those of --args.
gdb.execute("set args %s > /dev/null 2> %s" % (gdb.parameter("args"), os.environ.get("TRACE_ERR", "skill_trace.err")))
gdb.execute("run")
report()
