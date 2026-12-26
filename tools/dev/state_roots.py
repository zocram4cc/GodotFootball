#!/usr/bin/env python3
"""Which systems of PES's hold what a match reads of its start state, and which of PES's functions made them.

Usage: state_roots.py LIST.json STATE_DIR IMAGE [--top N]        LIST.json: tools/dev/state_reads.py --out

A root is a word of the program's own data that points into the rest of the memory. Every byte read there is given to the root nearest to it
along the pointers the match itself read. A block's class is the one its virtual table names. Needs numpy.
"""
import argparse
import bisect
import collections
import json
import mmap
import struct

import numpy as np

BASE = 0x140000000
IMAGE_END = 0x15E000000
CODE = (0x140001000, 0x14252E000)
PACKED = (0x143D14000, 0x15B951000)    # .impdata: PES's functions lie there too
VTABLES = (0x142400000, 0x143600000)
PDATA, PDATA_BYTES = 0x143AC5000, 0x1D1000
LOWEST_POINTER = 0x1000000
FILE_RUN = 100_000                     # so many bytes read in one go are a file being copied: no pointers in there
FAR = 1 << 32


class Memory:
    def __init__(self, state, image):
        self.files = [open(state + "/mem.bin", "rb"), open(image, "rb")]
        self.maps = [mmap.mmap(f.fileno(), 0, prot=mmap.PROT_READ) for f in self.files]
        self.ranges = sorted([int(x, 16) for x in line.split()] for line in open(state + "/native_maps.txt"))
        self.starts = [r[0] for r in self.ranges]
        self.classes = {}

    def read(self, va, size):
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0 or va + size > self.ranges[i][0] + self.ranges[i][1]:
            return None
        start, _, offset, source = self.ranges[i]
        return self.maps[source != 0][offset + va - start:offset + va - start + size]  # 1 and 3: the program, at its address in the image

    def word(self, va):
        raw = self.read(va, 8)
        return struct.unpack("<Q", raw)[0] if raw else 0

    def points(self, value):
        """Whether the value can be an address outside the program."""
        return (value % 4 == 0 and value > LOWEST_POINTER and not FAR <= value < IMAGE_END and self.read(value, 1) is not None)

    def class_of(self, block):
        table = self.word(block)
        if table not in self.classes:
            self.classes[table] = self.class_of_table(table)
        return self.classes[table]

    def class_of_table(self, table):
        locator = self.word(table - 8) if VTABLES[0] <= table < VTABLES[1] else 0
        raw = self.read(locator, 24) if BASE < locator < IMAGE_END else None
        if not raw:
            return ""
        signature, _, _, descriptor, _, itself = struct.unpack("<6I", raw)
        name = self.read(BASE + descriptor + 16, 120) if signature == 1 and BASE + itself == locator else None
        return name.split(b"\0")[0].decode("latin-1")[4:].strip("@") if name else ""


def writers(memory, cells):
    """{cell: the functions that store a register there} by the instruction mov [rip + distance], register."""
    image = np.frombuffer(memory.maps[1], np.uint8)
    table = np.frombuffer(memory.maps[1], "<u4", PDATA_BYTES // 12 * 3, PDATA - BASE).reshape(-1, 3)
    functions = np.sort(table[table[:, 0] > 0][:, 0]).astype(np.int64) + BASE
    wanted, found = np.array(sorted(cells)), collections.defaultdict(set)
    for low, high in (CODE, PACKED):
        code = image[low - BASE:high - BASE]
        at = np.nonzero((code[1:-6] == 0x89) & ((code[:-7] & 0xF8) == 0x48) & ((code[2:-5] & 0xC7) == 5))[0]
        distance = sum(code[at + 3 + i].astype(np.int64) << 8 * i for i in range(4))
        distance = np.where(distance >= 1 << 31, distance - (1 << 32), distance)
        target = low + at + 7 + distance
        hit = np.isin(target, wanted)
        for cell, function in zip(target[hit], functions[np.searchsorted(functions, low + at[hit], side="right") - 1]):
            found[int(cell)].add(int(function))
    return found


def share_out(memory, runs):
    """({root: (bytes, blocks, classes inside)}, bytes no root leads to)."""
    inside = lambda va: BASE <= va < IMAGE_END
    pointers, roots = {}, {}
    for va, size, _, _ in runs:
        if size > FILE_RUN:
            continue
        for cell in range((va + 7) & ~7, va + size - 7, 8):
            value = memory.word(cell)
            if memory.points(value):
                (roots if inside(cell) else pointers)[cell] = value
    targets = sorted(set(pointers.values()) | set(roots.values()))
    block = lambda va: targets[max(bisect.bisect_right(targets, va) - 1, 0)]
    read, leads_to = collections.Counter(), collections.defaultdict(set)
    for va, size, _, _ in runs:
        if not inside(va):
            read[block(va)] += size
    for cell, value in pointers.items():
        leads_to[block(cell)].add(value)
    root_of, queue = {}, collections.deque()
    for cell, value in sorted(roots.items()):
        if value not in root_of:
            root_of[value] = cell
            queue.append(value)
    while queue:
        here = queue.popleft()
        for value in leads_to[here]:
            if value not in root_of:
                root_of[value] = root_of[here]
                queue.append(value)
    shares, lost = {}, 0
    for at, size in read.items():
        if at not in root_of:
            lost += size
            continue
        total, blocks, classes = shares.get(root_of[at], (0, 0, collections.Counter()))
        classes[memory.class_of(at)] += size
        shares[root_of[at]] = (total + size, blocks + 1, classes)
    return shares, lost


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("list", "state", "image"):
        ap.add_argument(name)
    ap.add_argument("--top", type=int, default=40)
    args = ap.parse_args()
    memory = Memory(args.state, args.image)
    shares, lost = share_out(memory, json.load(open(args.list)))
    made_by = writers(memory, shares)
    print("%d roots, %d bytes; %d bytes no root leads to" % (len(shares), sum(s[0] for s in shares.values()), lost))
    for cell, (total, blocks, classes) in sorted(shares.items(), key=lambda s: -s[1][0])[:args.top]:
        names = [name for name, _ in classes.most_common(3) if name]
        print("%#x %9d bytes %5d blocks  by %s  %s"
              % (cell, total, blocks, ",".join("%#x" % f for f in sorted(made_by[cell])[:3]) or "-", " ".join(names)))


if __name__ == "__main__":
    main()
