#!/usr/bin/env python3
"""Sorts code of the game that lies among the packer's by what it is, for pes_match_emulate's PES_BOOT.

Usage: packed_places.py IMAGE PLAIN_FILE ADDRESS...

Walks the code from each address (jumps followed, calls not). Ordinary code: its instructions' addresses go into PLAIN_FILE, which PES_PLAIN
names to the emulator. Scrambled code (it saves the flags and shuffles the stack to hide what it does) and code that looks at the machine or at
a debugger is named and never added: such a function is written anew from what its callers expect, or left out. Needs capstone.
"""
import mmap
import sys

import capstone

IMAGE_BASE = 0x140000000
PACKED = 0x143D14000            # from here on lies the packer's section
LONGEST = 16                    # bytes of an instruction, rounded up
MOST = 4000                     # instructions followed from one address
SHUFFLES = {"pushfq", "popfq", "pushfd", "popfd"}
LOOKS_AT_THE_MACHINE = {"cpuid", "rdtsc", "rdtscp", "syscall", "sysenter", "int", "int1", "xgetbv", "sidt", "sgdt", "sldt", "in"}


def walk(code, decoder, start):
    """What the code at `start` is, and the addresses of its instructions."""
    seen, work = set(), [start]
    while work:
        va = work.pop()
        while va not in seen and len(seen) < MOST:
            at = va - IMAGE_BASE
            step = next(decoder.disasm(code[at:at + LONGEST], va, 1), None)
            if step is None:
                return "broken at %#x" % va, seen
            seen.add(va)
            if step.mnemonic in SHUFFLES or step.op_str == "rsp, qword ptr [rsp]":
                return "scrambled at %#x" % va, seen
            if step.mnemonic in LOOKS_AT_THE_MACHINE:
                return "looks at the machine (%s) at %#x" % (step.mnemonic, va), seen
            if step.mnemonic[0] == "j" and step.op_str.startswith("0x"):
                to = int(step.op_str, 16)
                if to >= PACKED:
                    work.append(to)
            if step.mnemonic in ("ret", "jmp", "int3"):
                break
            va += step.size
    return "plain", seen


def main():
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    with open(sys.argv[1], "rb") as image:
        code = mmap.mmap(image.fileno(), 0, access=mmap.ACCESS_READ)
        decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        other = 0
        with open(sys.argv[2], "a") as plain:
            for start in sys.argv[3:]:
                kind, seen = walk(code, decoder, int(start, 16))
                print(start, kind, len(seen))
                if kind == "plain":
                    plain.writelines("%x\n" % va for va in sorted(seen))
                else:
                    other += 1
    raise SystemExit(1 if other else 0)


if __name__ == "__main__":
    main()
