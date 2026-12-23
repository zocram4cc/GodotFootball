#!/usr/bin/env python3
"""test_segment_move.py: an instruction with a segment register as operand is a trap where it stands, not the end of the whole function.

PES's code has none: they are data behind the packer's hidden `ret`s (0x15AE372A7 `mov gs, [rcx+0x57]`, 0x15A00E5C6 `mov ss, [rbx+0x52]`), and
the functions around them ran in the match but did not translate. Exit 0 green, 1 red.
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import test_image_identity  # noqa: E402  (its synthetic image)
import xlate  # noqa: E402

LINES = [(0x140001000, "MOV", ["rax", "rcx"]), (0x140001003, "RET", []), (0x140001004, "MOV", ["gs", "word ptr [rcx + 0x57]"]),
         (0x140001007, "PUSH", ["fs"]), (0x140001009, "MOV", ["eax", "ss"]), (0x14000100B, "RET", [])]


def main():
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "image.bin")
        test_image_identity.make_image(path)
        em = xlate.Emitter(xlate.Image(path), "0x140001000", frozenset())
        body = "\n".join(xlate.emit_function(em, "0x140001000", LINES, set(), {}, frozenset()))
    checks = [("each is a trap", body.count("__builtin_trap();") == 3 and body.count("/*UNHANDLED") == 3),
              ("the code before them stays", "s.gpr[0] = " in body and body.count("return;") == 2)]
    for name, ok in checks:
        print(("ok   " if ok else "FAIL ") + name)
    return 0 if all(ok for _, ok in checks) else 1


if __name__ == "__main__":
    sys.exit(main())
