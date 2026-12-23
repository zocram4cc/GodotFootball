#!/usr/bin/env python3
"""test_data_tables.py: what the whole pass takes from a data table (gen_translated.pointer_run, guard_count). No image."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_translated as g  # noqa: E402

TABLE = 0x143449DB0
# two functions, a label inside the first, then the next jump table (no gap), then data
SLOTS = [0x140001000, 0x140001010, 0x140002000, 0x140003000, 8]


class Image:
    def read(self, va, n):
        return SLOTS[(va - TABLE) // 8].to_bytes(n, "little")


class Entries:
    def is_boundary(self, va):
        return va != 0x140001010


class DataTables(unittest.TestCase):
    def test_a_table_holds_functions_up_to_the_first_other_word(self):
        self.assertEqual(g.pointer_run(Image(), Entries(), TABLE), {0x140001000, 0x140002000, 0x140003000})

    def test_a_jump_table_holds_its_labels_and_stops_at_its_guard(self):
        lines = [(0, "CMP", ["r15d", "1"]), (4, "JA", ["0x40"]), (10, "LEA", ["rax", "[rip - 0x11]"]),
                 (17, "JMP", ["qword ptr [rax + r15*8 + 0x3449db0]"])]
        self.assertEqual(g.pointer_run(Image(), Entries(), TABLE, g.guard_count(lines, 3)), {0x140001000, 0x140001010})

    def test_an_unguarded_jump_has_no_table_size(self):
        self.assertEqual(g.guard_count([(0, "MOV", ["r15d", "1"]), (6, "JMP", ["qword ptr [rax + r15*8]"])], 1), 0)


if __name__ == "__main__":
    unittest.main()
