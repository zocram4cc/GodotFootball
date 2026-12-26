#!/usr/bin/env python3
"""What a match reads of the state directory it starts from: adds up a file of pes_match_reads (apps/pes_match_reads.hpp).

Usage: state_reads.py READS PROGRAM STATE_DIR IMAGE --out LIST.json

A byte counts when an instruction read it before any had written it. LIST.json gets every run of such bytes: its address and length, the
function that read it first and in which frame. Needs capstone (GF_DIFF_PYTHON).
"""
import argparse
import bisect
import collections
import json
import struct
import subprocess
import sys

import capstone
from capstone import x86

ACCESS = struct.Struct("<QQiI4Q")  # address, instruction, frame, whether it writes, return addresses
HEADER = struct.Struct("<Q")
PAGE = 0x1000
WORD = 4  # the recorder notes each of these once: a later read of its other bytes is not in the file
IMAGE_BASE = 0x140000000
UNKNOWN, READ, WRITTEN = 0, 1, 2
MB = 1 << 20


class Program:
    """pes_match_reads itself: which function an instruction lies in, and what it touches."""

    def __init__(self, path, guard_state):
        self.bytes = open(path, "rb").read()
        symbols = []
        for line in subprocess.run(["nm", "-C", "--defined-only", path], check=True, capture_output=True, text=True).stdout.splitlines():
            at, kind, name = line.split(" ", 2)
            if kind in "tTwW":
                symbols.append((int(at, 16), name))
        symbols.sort()
        self.starts, self.names = [s[0] for s in symbols], [s[1] for s in symbols]
        self.base = guard_state - next(at for at, name in symbols if name == "GuardState()")
        self.segments = self.load_segments()
        self.decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.decoder.detail = True
        self.touched = {}

    def load_segments(self):
        table, entry, count = struct.unpack_from("<Q", self.bytes, 32)[0], *struct.unpack_from("<HH", self.bytes, 54)
        segments = []
        for i in range(count):
            kind, _, offset, va, _, size = struct.unpack_from("<IIQQQQ", self.bytes, table + i * entry)
            if kind == 1:  # PT_LOAD
                segments.append((va, size, offset))
        return segments

    def function(self, instruction):
        name = self.names[bisect.bisect_right(self.starts, instruction - self.base) - 1]
        return name.split("(")[0]

    def reader(self, instruction, callers):
        """The innermost function of PES's on the way to the access; without one, this program's own."""
        names = [self.function(at) for at in (instruction, *callers) if at]
        return next((name for name in names if name.startswith("pes_fn_")), names[0])

    def access(self, instruction):
        """Its length in memory, and whether it reads what it writes."""
        known = self.touched.get(instruction)
        if known is None:
            va = instruction - self.base
            offset = next(o + va - v for v, size, o in self.segments if v <= va < v + size)
            one = next(self.decoder.disasm(self.bytes[offset:offset + 15], va))
            memory = [o for o in one.operands if o.type == x86.X86_OP_MEM]
            size = max((o.size for o in memory), default=8)
            known = self.touched[instruction] = (size, any(o.access == capstone.CS_AC_READ | capstone.CS_AC_WRITE for o in memory))
        return known


def replay(accesses, program):
    """{page: a mark per byte}, and the first reader of each run's first byte."""
    pages, firsts = collections.defaultdict(lambda: bytearray(PAGE)), {}
    for va, instruction, frame, writes, *callers in accesses:
        size, reads_too = program.access(instruction)
        first, last = va, va + size
        if reads_too or not writes:
            first, last = first // WORD * WORD, (last + WORD - 1) // WORD * WORD
        for at in range(first, last):
            marks = pages[at // PAGE]
            if marks[at % PAGE] != UNKNOWN:
                continue
            if writes and not reads_too:
                marks[at % PAGE] = WRITTEN
            else:
                marks[at % PAGE] = READ
                firsts[at] = (instruction, frame, callers)
    return pages, firsts


def runs(firsts, program):
    """Neighbouring bytes with the same first reader, as one."""
    out = []
    for at in sorted(firsts):
        instruction, frame, callers = firsts[at]
        function = program.reader(instruction, callers)
        if out and out[-1][0] + out[-1][1] == at and out[-1][2] == function:
            out[-1][1] += 1
        else:
            out.append([at, 1, function, frame])
    return out


def sections(image):
    head = image.read(PAGE)
    pe = struct.unpack_from("<I", head, 0x3C)[0]
    count, optional = struct.unpack_from("<H", head, pe + 6)[0], struct.unpack_from("<H", head, pe + 20)[0]
    found = []
    for i in range(count):
        at = pe + 24 + optional + 40 * i
        size, va = struct.unpack_from("<II", head, at + 8)
        found.append((IMAGE_BASE + va, size, head[at:at + 8].rstrip(b"\0").decode("latin-1")))
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("reads", "program", "state", "image"):
        ap.add_argument(name)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    raw = open(args.reads, "rb").read()
    whole = (len(raw) - HEADER.size) // ACCESS.size * ACCESS.size  # a run still going on may have written half of one
    accesses = list(ACCESS.iter_unpack(raw[HEADER.size:HEADER.size + whole]))
    program = Program(args.program, HEADER.unpack_from(raw)[0])
    pages, firsts = replay(accesses, program)
    found = runs(firsts, program)
    json.dump(found, open(args.out, "w"))

    named = sections(open(args.image, "rb"))
    maps = sorted([int(x, 16) for x in line.split()] for line in open(args.state + "/native_maps.txt"))
    starts = [m[0] for m in maps]

    def place(va):
        for start, size, name in named:
            if start <= va < start + size:
                return "image " + name
        area = maps[bisect.bisect_right(starts, va) - 1]
        return "%#x (%.1f MB)" % (area[0], area[1] / MB)

    total, touched = collections.Counter(), collections.defaultdict(set)
    for va, size, _, _ in found:
        where = place(va)
        total[where] += size
        touched[where].add(va // PAGE)
    print("frames to %d, %d accesses noted, %d pages touched, %d bytes read from the state in %d runs"
          % (accesses[-1][2], len(accesses), len(pages), len(firsts), len(found)))
    for where, size in total.most_common(30):
        print("%10d bytes on %6d pages  %s" % (size, len(touched[where]), where))


if __name__ == "__main__":
    sys.exit(main())
