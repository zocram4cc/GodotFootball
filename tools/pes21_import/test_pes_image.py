#!/usr/bin/env python3
"""pes_image.Image: PES2021.exe as on disk reads as the program lies in memory, and a dump of the running game reads as it is.

Usage: python3 tools/pes21_import/test_pes_image.py"""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pes_image  # noqa: E402

PE, OPTIONAL_BYTES, HEADERS, IN_MEMORY = 0x80, 0xF0, 0x400, 0x4000
# (RVA, bytes in memory, place in the file, bytes in the file): the first is shorter in memory than in the file, the second longer.
SECTIONS = ((0x1000, 0x100, 0x400, 0x200), (0x2000, 0x300, 0x600, 0x200))


def exe():
    b = bytearray(0x800)
    b[:2] = b"MZ"
    struct.pack_into("<I", b, 0x3C, PE)
    b[PE:PE + 4] = b"PE\0\0"
    struct.pack_into("<H", b, PE + 6, len(SECTIONS))
    struct.pack_into("<H", b, PE + 20, OPTIONAL_BYTES)
    struct.pack_into("<II", b, PE + 24 + 56, IN_MEMORY, HEADERS)
    for i, (rva, room, raw, raw_size) in enumerate(SECTIONS):
        struct.pack_into("<4I", b, PE + 24 + OPTIONAL_BYTES + 40 * i + 8, room, rva, raw_size, raw)
        b[raw:raw + raw_size] = bytes([0x11 * (i + 1)]) * raw_size
    return bytes(b)


def in_memory():
    b = bytearray(IN_MEMORY)
    b[:HEADERS] = exe()[:HEADERS]
    b[0x1000:0x1100] = b"\x11" * 0x100
    b[0x2000:0x2200] = b"\x22" * 0x200
    return bytes(b)


class ImageTest(unittest.TestCase):
    def open(self, content):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        path = os.path.join(folder.name, "image")
        with open(path, "wb") as f:
            f.write(content)
        image = pes_image.Image(path)
        self.addCleanup(image.close)
        return image

    def test_exe_and_dump_read_alike(self):
        for content in (exe(), in_memory()):
            image = self.open(content)
            self.assertEqual(image.size, IN_MEMORY)
            self.assertEqual(image.read(), in_memory())

    def test_reads_across_sections_and_gaps(self):
        image, want = self.open(exe()), in_memory()
        for at, count in ((0x3F0, 0x20), (0x10F0, 0xF20), (0x11F0, 0x20), (0x21F0, 0x200), (0x3FF0, 0x100), (0, 0x2001)):
            self.assertEqual(image.pread(count, at), want[at:at + count], (hex(at), count))


if __name__ == "__main__":
    unittest.main()
