#!/usr/bin/env python3
"""A start state taken against a memory dump of PES, made into one that needs only PES2021.exe.

Usage: convert_state.py OLD_STATE IMAGE.bin PES2021.exe NEW_STATE        IMAGE.bin: the dump OLD_STATE was taken against

Such a state marks the pages that were the same as the dump's with source 1 and keeps none of them. NEW_STATE is a copy of it in which those
that are the same as the file's too carry source 3 (pes_match takes them from PES2021.exe), and the others, the game's variables among them,
lie in mem.bin (source 0). OLD_STATE is left as it is.
"""
import argparse
import mmap
import os
import subprocess
import tempfile

from lay_out import lay_out

PAGE = 0x1000
IMAGE_BASE = 0x140000000
DUMP, PROGRAM = 1, 3  # native_maps.txt's sources


def convert(old, image_path, exe, new):
    subprocess.run(["cp", "-a", "--sparse=always", old, new], check=True)
    with open(os.path.join(old, "native_maps.txt")) as f:
        ranges = [(int(va, 16), int(size, 16), int(offset, 16), int(source)) for va, size, offset, source in (line.split() for line in f)]
    runs = []

    def keep(va, offset, source):
        last = runs[-1] if runs else None
        if last and last[3] == source and last[0] + last[1] == va and last[2] + last[1] == offset:
            last[1] += PAGE
        else:
            runs.append([va, PAGE, offset, source])

    with tempfile.TemporaryDirectory() as d, open(image_path, "rb") as image_file, open(os.path.join(new, "mem.bin"), "r+b") as mem:
        laid = os.path.join(d, "PES2021.laid")
        lay_out(exe, laid)
        with open(laid, "rb") as laid_file:
            program = mmap.mmap(laid_file.fileno(), 0, access=mmap.ACCESS_READ)
            image = mmap.mmap(image_file.fileno(), 0, access=mmap.ACCESS_READ)
            end = (mem.seek(0, os.SEEK_END) + PAGE - 1) // PAGE * PAGE
            for va, size, offset, source in ranges:
                if source != DUMP:
                    runs.append([va, size, offset, source])
                    continue
                for at in range(0, size, PAGE):
                    rva = va + at - IMAGE_BASE
                    page = image[rva:rva + PAGE]
                    if page == program[rva:rva + PAGE]:
                        keep(va + at, rva, PROGRAM)
                    else:
                        mem.seek(end)
                        mem.write(page)
                        keep(va + at, end, 0)
                        end += PAGE
            mem.truncate(end)
    with open(os.path.join(new, "native_maps.txt"), "w") as f:
        f.writelines("%x %x %x %d\n" % tuple(r) for r in runs)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("old_state", "image", "exe", "new_state"):
        ap.add_argument(name)
    args = ap.parse_args()
    if os.path.exists(args.new_state):
        raise SystemExit("%s is there already" % args.new_state)
    convert(args.old_state, args.image, args.exe, args.new_state)


if __name__ == "__main__":
    main()
