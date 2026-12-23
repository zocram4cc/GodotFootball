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

    def test_a_table_of_pointers_names_its_own_body_s_labels(self):
        body = {0x140001000, 0x140001010, 0x140002000}
        img = Image()
        img.size = TABLE - g.xlate.BASE + 8 * len(SLOTS)
        jump = "qword ptr [r12 + rbx*8 + 0x3449db0]"
        self.assertEqual(g.xlate.own_table_labels(jump, body, img), body)
        self.assertEqual(g.xlate.own_table_labels(jump, {0x140005000}, img), set())
        load = [("LEA", ["rdx", "[0x%x]" % TABLE]), ("CDQE", [])]
        self.assertEqual(g.xlate.own_table_labels("qword ptr [rdx + rax*8]", body, img, load), body)
        self.assertEqual(g.xlate.own_table_labels("qword ptr [rdx + rax*8]", body, img, load + [("MOV", ["rdx", "rcx"])]), set())
        self.assertEqual(g.xlate.own_table_labels("qword ptr [rax + 0x98]", body, img), set())  # a virtual call
        self.assertEqual(g.xlate.own_table_labels("qword ptr [rip + 0x3449db0]", body, img), set())

    def test_a_pointer_s_origin_keeps_its_offset_and_not_its_loop_step(self):
        class Body:  # 0x140752A40's table pointer
            img = type("Img", (), {"size": 0x15B970000 - g.xlate.BASE})
            lines = [(0, "LEA", ["rsi", "[0x1425e7870]"]), (7, "LEA", ["r10", "[rsi + 4]"]),
                     (11, "LEA", ["r10", "[r10 + r11*4]"]), (15, "LEA", ["r10", "[r10 + 0x10]"])]
            defs = [{}, {"rsi": {0}}, {"r10": {1}}, {"r10": {2, 3}}]
        class Text:  # 0x140388EA0: rcx = the word, r8 = the text less the word, so r8 + rcx is in the text
            img = Body.img
            lines = [(0, "LEA", ["rcx", "[0x14257c818]"]), (7, "MOV", ["r8", "r9"]), (10, "SUB", ["r8", "rcx"]),
                     (13, "LEA", ["rdx", "[0x14257c864]"]), (20, "SUB", ["rdx", "rcx"])]
            defs = [{}, {"rcx": {0}}, {"rcx": {0}, "r8": {1}}, {"rcx": {0}, "r8": {2}}, {"rcx": {0}, "r8": {2}, "rdx": {3}},
                    {"rdx": {4}}]
        self.assertEqual(g.xlate.image_origins(Text, "r8", 4), {g.xlate.DIFFERENCE})
        self.assertEqual(g.xlate.image_origins(Text, "rdx", 5), set())
        self.assertEqual(g.xlate.image_origins(Body, "r10", 2), {0x1425E7874})
        self.assertEqual(g.xlate.image_origins(Body, "r10", 3), {0x1425E7874})

    def test_a_label_behind_a_jump_is_decoded_and_a_cut_instruction_is_not(self):
        import capstone
        import pdata
        at = 0x140001000
        code = b"\xe9\x00\x10\x00\x00" + b"\x31\xc0\xc3"  # jmp far; label: xor eax, eax; ret

        class Chunk(pdata.Pdata):
            def __init__(self):
                pass

            def ranges_of(self, va):
                return [(at, at + len(code))]

            def read(self, va, n):
                return code[va - at:va - at + n]
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        held = lambda label: [i.address - at for i in Chunk().decode(md, at, label)]
        self.assertEqual(held(None), [0])
        self.assertEqual(held(at + 5), [0, 5, 7])
        self.assertEqual(held(at + 2), [0])
        self.assertEqual(held(at + 0x100), [0])

    def test_a_branch_whose_next_instruction_is_elsewhere_jumps_there(self):
        import capstone
        import pdata
        at = 0x140001000
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        # test rax,rax ; je +0x10 | (another entry) | mov eax,1 ; ret
        body = list(md.disasm(b"\x48\x85\xc0\x74\x10", at)) + list(md.disasm(b"\xb8\x01\x00\x00\x00\xc3", at + 0x15))
        falls = pdata.falls(body)
        self.assertEqual(falls, {at + 3: at + 5})
        lines = [(i.address, i.mnemonic.upper(), [i.op_str] if i.op_str else []) for i in body]
        fall = (at + 3 + g.xlate.FALL_LINE, "JMP", ["0x%x" % (at + 5)])
        self.assertEqual(g.xlate.with_falls(lines, falls), lines[:2] + [fall] + lines[2:])
        self.assertEqual(g.xlate.with_falls(lines[2:], pdata.falls(body[2:])), lines[2:])
        call = [(at, "CALL", ["0x140002000"]), (at + 0x20, "RET", [])]  # a call that does not return
        self.assertEqual(g.xlate.with_falls(call, {at: at + 5})[1][1], "INT3")
        # the flags the rest of the function may read stay computed across the gap
        held = g.xlate.with_falls([(at, "CMP", ["eax", "1"]), (at + 3, "JE", ["0x%x" % (at + 0x15)]), (at + 0x15, "RET", [])], {at + 3: at + 5})
        self.assertEqual(g.xlate.live_flags(held, {})[0], g.xlate.ALL_FLAGS)

    def test_the_graphics_allocator_answers_a_block_only_where_the_caller_needs_one(self):
        import driver

        class Body:
            self_va = 0
            def __init__(self, ret):
                self.ret = ret
            def return_va(self):
                return self.ret
        stub = driver.MODEL_MAP["0x141957C50"]
        self.assertEqual(len(stub["blocks"]), 7)
        call = lambda ret: g.xlate.Emitter.emit_branch(Body(ret), "CALL", ["0x141957c50"], ret - 5, {"stubs": {"0x141957C50": stub}})
        self.assertIn("pes_service_gfx_device_block(s);", call(0x1419C9332))
        self.assertIn("pes_service_gfx_device_alloc(s);", call(0x14195BD65))

    def test_an_unguarded_jump_has_no_table_size(self):
        self.assertEqual(g.guard_count([(0, "MOV", ["r15d", "1"]), (6, "JMP", ["qword ptr [rax + r15*8]"])], 1), 0)


if __name__ == "__main__":
    unittest.main()
