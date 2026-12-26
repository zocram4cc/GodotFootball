#!/usr/bin/env python3
"""PES2021.exe laid out as it lies in memory (file offset = VA - 0x140000000): what the translator reads, and what take_state.py compares
the running game's memory with. apps/pes_match_program.cpp lays the same out in the match program."""
import os
import struct


def lay_out(exe, to):
    """Writes exe to `to` as it lies in memory (file offset = VA - image base), which is what the translator reads."""
    with open(exe, "rb") as f, open(to + ".new", "wb") as out:
        head = f.read(0x1000)
        pe = struct.unpack_from("<I", head, 0x3C)[0]
        count, optional = struct.unpack_from("<H", head, pe + 6)[0], struct.unpack_from("<H", head, pe + 20)[0]
        table = pe + 24 + optional
        image_bytes, header_bytes = struct.unpack_from("<II", head, pe + 24 + 56)
        out.write(head[:header_bytes])
        f.seek(table)
        sections = f.read(40 * count)
        for i in range(count):
            size, rva, held, raw = struct.unpack_from("<IIII", sections, 40 * i + 8)
            f.seek(raw)
            out.seek(rva)
            out.write(f.read(min(held, (size + 0xFFF) & ~0xFFF)))  # Windows maps the file's bytes to the end of the last page
        out.truncate(image_bytes)
    os.replace(to + ".new", to)
