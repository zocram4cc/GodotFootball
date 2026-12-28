# TRACE_OUT=out.txt gdb -batch -nx -x tools/dev/card_trace.py --args pes_match_emulate ...: counts what reaches the card places of docs/re/pes-re-card-triggers.md
# Each output line: hits, function, what it was asked with ("from" is the PES call that asked). TRACE_ERR takes the program's own messages.
import collections
import os

import gdb

COUNTS = collections.Counter()
RCX, RSP, R8, R9 = 1, 4, 8, 9  # places in PesState::gpr, its first member


def read(address, size):
    return int.from_bytes(bytes(gdb.selected_inferior().read_memory(address, size)), "little")


def signed(address):
    value = read(address, 4)
    return value - (1 << 32) if value & 0x80000000 else value


def site(g):
    return "%x" % (read(g[RSP], 8) - 5)


# What to note at the entry of each function; the stack arguments are PES's fifth (+0x28) and sixth (+0x30).
NOTES = {
    "1407DDD10": lambda g: ("command", signed(g[R9] + 4)),
    "1407D9F90": lambda g: ("command", signed(g[R9] + 4), "sector", signed(g[RSP] + 0x28), "speed", signed(g[RSP] + 0x30)),
    "1407D9570": lambda g: ("kind", g[R8] & 0xFFFFFFFF, "speed", signed(g[RSP] + 0x28)),
    "1407DA3C0": lambda g: ("sector", signed(g[RSP] + 0x28)),
    "1406B3920": lambda g: ("special", g[R8] & 0xFFFFFFFF, "from", site(g)),
    "140A641D0": lambda g: ("number", g[R8] & 0xFFFFFFFF, "from", site(g)),
    "1406B3560": lambda g: ("list", g[R9] & 0xFFFFFFFF, "motion", g[R8] & 0xFFFFFFFF, "from", site(g)),
    "14084D7F0": lambda g: ("trick", signed(g[RSP] + 0x28)),
    "140851580": lambda g: ("motion", signed(g[RCX] + 0x1C), "open", read(g[RCX] + 0xF2, 1)),
    "14071E570": lambda g: ("from", site(g)),
    "1407ABBF0": lambda g: ("from", site(g)),
    "1407BF870": lambda g: ("from", site(g)),
    "1407DC650": lambda g: ("from", site(g)),
    "14080E9D0": lambda g: ("from", site(g)),
    "14048B070": lambda g: ("way", g[R9] & 0xFFFFFFFF),
    "14048A9A0": lambda g: (),
    "14048A580": lambda g: ("side", g[R8] & 0xFFFFFFFF),
    "140478190": lambda g: (),
}


class Count(gdb.Breakpoint):
    def __init__(self, va, note):
        # "*": the first instruction, where the PesState is still in rdi.
        super().__init__("*'pes_fn_%s(PesState&)'" % va)
        self.va, self.note = va, note

    def stop(self):
        state = int(gdb.parse_and_eval("$rdi"))
        try:
            g = [read(state + 8 * i, 8) for i in range(10)]
            COUNTS[(self.va,) + self.note(g)] += 1
        except gdb.MemoryError:
            COUNTS[(self.va, "unreadable")] += 1
        return False


def report():
    with open(os.environ.get("TRACE_OUT", "card_trace.txt"), "w") as out:
        for key, hits in sorted(COUNTS.items(), key=lambda item: str(item[0])):
            out.write("%d\t%s\n" % (hits, " ".join(str(part) for part in key)))


gdb.execute("set pagination off")
gdb.execute("set breakpoint pending on")
gdb.execute("handle SIGPIPE nostop noprint pass")
for va, note in NOTES.items():
    Count(va, note)
# "run" with words of its own would forget the program's: they go behind those of --args.
gdb.execute("set args %s > /dev/null 2> %s" % (gdb.parameter("args"), os.environ.get("TRACE_ERR", "card_trace.err")))
gdb.execute("run")
report()
