#!/usr/bin/env python3
"""A listed function whose .pdata chunk below it ends in a `ret` (PES 0x14016D490, its chunk at 0x14016D480) is translated from its entry: the
decode from the lowest byte ends at that ret, and the body's `goto` to the entry had no label, so the unit did not compile.
Usage: GF_DIFF_PYTHON=<venv python> python3 test_entry_behind_ret.py
"""
import os
import re
import struct
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pdata  # noqa: E402

BASE = pdata.IMAGE_BASE
FN, ENTRY = BASE + 0x1000, BASE + 0x1001
pdata.KNOWN = frozenset()
import xlate  # noqa: E402

UNWIND = 0x600


def build_image(path):
    """ENTRY: mov edx,ecx ; ret, a .pdata entry. FN below it: ret, a chunk chained to ENTRY's entry."""
    img = bytearray(0x40000)
    struct.pack_into("<I", img, 0x3C, 0x80)
    img[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", img, 0x84, 0x8664, 0, 0, 0, 0, 240, 0)
    struct.pack_into("<II", img, 0x98 + 112 + 24, 0x400, 24)
    main = (ENTRY - BASE, ENTRY - BASE + 3, UNWIND)
    struct.pack_into("<III", img, 0x400, FN - BASE, FN - BASE + 1, UNWIND + 8)
    struct.pack_into("<III", img, 0x40C, *main)
    img[UNWIND:UNWIND + 4] = bytes([0x01, 0, 0, 0])
    img[UNWIND + 8:UNWIND + 12] = bytes([0x21, 0, 0, 0])  # UNW_FLAG_CHAININFO: the parent's entry follows
    struct.pack_into("<III", img, UNWIND + 12, *main)
    img[0x1000:0x1200] = b"\xcc" * 0x200
    img[0x1000:0x1004] = b"\xc3\x89\xca\xc3"
    with open(path, "wb") as f:
        f.write(img)


class EntryBehindRet(unittest.TestCase):
    def test_the_body_from_the_entry_compiles_and_holds_its_code(self):
        with tempfile.TemporaryDirectory() as d:
            image = os.path.join(d, "img.bin")
            build_image(image)
            src, why = xlate.translate_one(image, "", "0x%X" % ENTRY, {"0x%X" % ENTRY})
        self.assertEqual(why, [])
        text = "\n".join(src)
        self.assertEqual(set(re.findall(r"goto (L_\w+);", text)) - set(re.findall(r"(L_\w+):", text)), set())  # a goto with no label does not compile
        self.assertRegex(text, r"s\.gpr\[2\] = [^\n]*s\.gpr\[1\]")  # the entry's mov edx,ecx

if __name__ == "__main__":
    unittest.main()
