#!/usr/bin/env python3
"""A state directory of a PES that has not started yet: made from the program file alone, for pes_match_emulate's PES_BOOT.

Usage: blank_state.py PES2021.exe IMAGE STATE_DIR

The image gives everything but the program's variables; those come from the file, as Windows lays them down (.data, its tail zero). Beside
them stand one thread's block, its thread-local variables and an empty stack.
"""
import os
import struct
import sys

IMAGE_BASE = 0x140000000
PAGE = 0x1000
DATA = b".data"
TLS_DIRECTORY = 9              # its number among the data directories of the file's header
THREAD = 0x7F0000000           # where the thread's block, its variables and its stack go: nothing of PES's lies there
STACK_BYTES = 0x800000
STACK_ROOM = 0x1000            # left free above the first call
(TEB_STACK_BASE, TEB_STACK_LIMIT, TEB_SELF, TEB_TLS, TEB_PEB) = (0x08, 0x10, 0x30, 0x58, 0x60)
TLS_POINTERS = 64
RSP = 4
MXCSR_START = 0x1F80           # every exception masked, as Windows starts a thread
FLAGS_START = 0x202


def up(value):
    return (value + PAGE - 1) // PAGE * PAGE


class File:
    def __init__(self, path):
        self.raw = open(path, "rb").read()
        self.pe = struct.unpack_from("<I", self.raw, 0x3C)[0]
        count, optional = struct.unpack_from("<H", self.raw, self.pe + 6)[0], struct.unpack_from("<H", self.raw, self.pe + 20)[0]
        self.sections = []
        for i in range(count):
            at = self.pe + 24 + optional + 40 * i
            size, va, raw_size, offset = struct.unpack_from("<4I", self.raw, at + 8)
            self.sections.append((self.raw[at:at + 8].rstrip(b"\0"), va, size, raw_size, offset))

    def at(self, va, size):
        for _, start, room, raw_size, offset in self.sections:
            if start <= va - IMAGE_BASE < start + room:
                begin = va - IMAGE_BASE - start
                held = self.raw[offset + begin:offset + min(begin + size, raw_size)]
                return held + bytes(size - len(held))
        raise SystemExit("the file has nothing at %#x" % va)

    def tls(self):
        directory = struct.unpack_from("<I", self.raw, self.pe + 24 + 112 + 8 * TLS_DIRECTORY)[0]
        begin, end, index, _, zeros, _ = struct.unpack("<QQQQII", self.at(IMAGE_BASE + directory, 40))
        return self.at(begin, end - begin) + bytes(zeros), index


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    exe, image, to = File(sys.argv[1]), sys.argv[2], sys.argv[3]
    os.makedirs(to)
    _, va, size, raw_size, offset = next(s for s in exe.sections if s[0] == DATA)
    data = bytearray(exe.raw[offset:offset + min(size, raw_size)])
    data += bytes(up(size) - len(data))
    data_at = IMAGE_BASE + va
    variables, index = exe.tls()
    struct.pack_into("<I", data, index - data_at, 0)

    teb, peb, pointers, block = THREAD, THREAD + 2 * PAGE, THREAD + 3 * PAGE, THREAD + 4 * PAGE
    stack = block + up(len(variables)) + PAGE
    top = stack + STACK_BYTES
    thread = bytearray(top - THREAD)
    for field, value in ((TEB_STACK_BASE, top), (TEB_STACK_LIMIT, stack), (TEB_SELF, teb), (TEB_TLS, pointers), (TEB_PEB, peb)):
        struct.pack_into("<Q", thread, field, value)
    struct.pack_into("<Q", thread, pointers - THREAD, block)
    thread[block - THREAD:block - THREAD + len(variables)] = variables

    with open(to + "/mem.bin", "wb") as mem:
        mem.write(data)
        mem.write(thread)
    end = os.path.getsize(image) // PAGE * PAGE
    with open(to + "/native_maps.txt", "w") as maps:
        maps.write("%x %x %x 1\n" % (IMAGE_BASE, va, 0))
        maps.write("%x %x %x 0\n" % (data_at, len(data), 0))
        after = va + len(data)
        maps.write("%x %x %x 1\n" % (IMAGE_BASE + after, end - after, after))
        maps.write("%x %x %x 0\n" % (THREAD, len(thread), len(data)))
    registers = [0] * 16
    registers[RSP] = top - STACK_ROOM
    with open(to + "/native_ctx.bin", "wb") as ctx:  # CapturedContext: entry, ret, teb, flags, mxcsr, 16 registers, 16 of 128 bits
        ctx.write(struct.pack("<5Q", 0, 0, teb, FLAGS_START, MXCSR_START) + struct.pack("<16Q", *registers) + bytes(16 * 16))
    open(to + "/start.txt", "w").close()


if __name__ == "__main__":
    main()
