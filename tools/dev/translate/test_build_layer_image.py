#!/usr/bin/env python3
"""test_build_layer_image.py: tools/build_pes_layer.sh refuses an executable that is not the one the address list was made for.

A missing file and another file each end it with one sentence, before it writes anything. The one it was made for is laid out as
it lies in memory, each section at its address. Exit 0 green, 1 red.
"""
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import layer_list  # noqa: E402

COMMAND = os.path.join(HERE, "..", "..", "build_pes_layer.sh")


def main():
    failed = []

    def check(name, ok):
        print(("ok   " if ok else "FAIL ") + name)
        if not ok:
            failed.append(name)

    with tempfile.TemporaryDirectory() as d:
        text_path, out = (os.path.join(d, n) for n in ("notes.txt", "out"))
        with open(text_path, "w") as f:
            f.write("no program\n")
        for name, exe, says in (("a missing file", os.path.join(d, "absent"), "no file"),
                                ("another file", text_path, "not the PES2021.exe")):
            r = subprocess.run(["bash", COMMAND, "--exe", exe, "--out", out], capture_output=True, text=True,
                               env={**os.environ, "GF_DIFF_PYTHON": sys.executable})
            check("%s is refused in one line that says so: %s" % (name, r.stderr.strip()[-300:]),
                  r.returncode != 0 and len(r.stderr.strip().splitlines()) == 1 and says in r.stderr and not os.path.exists(out))

        # A file of two sections aligned as PES2021.exe's are: to 0x200 in the file, to pages in memory.
        exe, laid = os.path.join(d, "program.exe"), os.path.join(d, "program.laid")
        head = bytearray(0x600)
        head[0:2] = b"MZ"
        struct.pack_into("<I", head, 0x3C, 0x80)
        head[0x80:0x84] = b"PE\0\0"
        struct.pack_into("<H", head, 0x80 + 6, 2)
        struct.pack_into("<H", head, 0x80 + 20, 240)
        struct.pack_into("<II", head, 0x80 + 24 + 56, 0x4000, 0x600)
        for i, (size, rva, held, raw) in enumerate(((0x10, 0x1000, 0x200, 0x600), (0x1800, 0x2000, 0x200, 0x800))):
            struct.pack_into("<IIII", head, 0x80 + 24 + 240 + 40 * i + 8, size, rva, held, raw)
        with open(exe, "wb") as f:
            f.write(head + b"A" * 0x200 + b"B" * 0x200)
        layer_list.lay_out(exe, laid)
        with open(laid, "rb") as f:
            flat = f.read()
        check("each section lies at its address as Windows lays it: what the file holds, past its size in memory too, and zeros behind that",
              len(flat) == 0x4000 and flat[:2] == b"MZ" and flat[0x1000:0x1200] == b"A" * 0x200 and flat[0x1200:0x2000] == bytes(0xE00)
              and flat[0x2000:0x2200] == b"B" * 0x200 and flat[0x2200:] == bytes(0x1E00))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
