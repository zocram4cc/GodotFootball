#!/usr/bin/env python3
"""A function's body is its .pdata range plus the unwind chunks chained to it: every decoder reads exactly that.

Synthetic image (no game bytes), VA = base + file offset:
  0x1200 H   .pdata root   test rax,rax ; jne 0x1230 ; ret ; [0x1206] mov eax,2 ; ret     (0x1206 is reached only from the cold chunk)
  0x120c..   inline data in H's own range (a jump table), starting with a `jmp 0x1301` (an address inside G)
  0x1218..   garbage between the parts                                                       (the old decode ran through it)
  0x1230 C1  chunk of H    mov eax,1                                                       (chained to H)
  0x1235 C2  chunk of C1   jmp 0x1206                                                      (contiguous with C1; chained to C1: a chain of two)
  0x1300 G   .pdata root   mov rax,rbx ; ret
Regression: PES 0x14084DF20 (range ends at 0x14084E20F with `jmp 0x140857010`) decoded on through the 64 KiB window and
reached `jmp 0x140850CA6`, an address inside .pdata function 0x140850A79; the closure walk then refused it.
The real-image tests need PES_EXE (the unpacked image) and skip without it.

usage: test_extent.py   (harness Python: capstone)
"""
import os
import struct
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "diffharness"))
import closure  # noqa: E402
import pdata  # noqa: E402
import xlate  # noqa: E402
from specgen import analyze as AN  # noqa: E402
from specgen import classify as C  # noqa: E402

BASE = pdata.IMAGE_BASE
H, C1, C2, G = BASE + 0x1200, BASE + 0x1230, BASE + 0x1235, BASE + 0x1300
H_ISLAND = BASE + 0x1206
GAP = range(BASE + 0x120C, BASE + 0x1230)  # data and garbage: decoded by no walk
REAL = os.environ.get("PES_EXE")


def build_image(path):
    img = bytearray(0x20000)
    struct.pack_into("<I", img, 0x3C, 0x80)
    img[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", img, 0x84, 0x8664, 0, 0, 0, 0, 240, 0)
    root_u, c1_u, c2_u, framed_u = 0x600, 0x610, 0x630, 0x650
    entries = [(0x1200, 0x1218, root_u), (0x1230, 0x1235, c1_u), (0x1235, 0x123A, c2_u), (0x1300, 0x1304, root_u),
               (0x1400, 0x1405, root_u), (0x1405, 0x140B, root_u), (0x1440, 0x1445, root_u), (0x1445, 0x1446, root_u),
               (0x1460, 0x1462, root_u), (0x1462, 0x1463, root_u), (0x1480, 0x1486, root_u), (0x14A0, 0x14A6, root_u),
               (0x14C0, 0x14C5, root_u), (0x14E0, 0x14E1, root_u), (0x1500, 0x150A, root_u), (0x1600, 0x1630, root_u),
               (0x1700, 0x170A, root_u), (0x170A, 0x170F, framed_u), (0x11520, 0x11521, root_u)]
    struct.pack_into("<II", img, 0x98 + 112 + 24, 0x400, 12 * len(entries))
    for i, e in enumerate(entries):
        struct.pack_into("<III", img, 0x400 + 12 * i, *e)
    img[root_u:root_u + 4] = bytes([0x01, 0, 0, 0])  # version 1, no flags, no codes
    img[c1_u:c1_u + 4] = bytes([0x21, 0, 0, 0])      # flags 4 = UNW_FLAG_CHAININFO, no codes
    struct.pack_into("<III", img, c1_u + 4, 0x1200, 0x1218, root_u)   # the parent RUNTIME_FUNCTION follows the codes
    img[c2_u:c2_u + 4] = bytes([0x21, 0, 0, 0])
    struct.pack_into("<III", img, c2_u + 4, 0x1230, 0x1235, c1_u)
    img[framed_u:framed_u + 6] = bytes([0x01, 0, 1, 0, 0, 0x42])  # one code, at offset 0: a stack allocation of 0x28 bytes
    for off in range(0x1000, 0x1500):
        img[off] = 0xCC
    # sub rsp,0x28 ; call G ; nop | add rsp,0x28 ; ret: the second entry starts with the frame (0x140024FAB)
    img[0x1700:0x170F] = bytes.fromhex("4883ec28") + b"\xe8" + struct.pack("<i", 0x1300 - 0x1709) + bytes.fromhex("90" "4883c428" "c3")
    img[0x1200:0x120C] = bytes.fromhex("4885c0" "752b" "c3" "b802000000" "c3")
    img[0x120C:0x1211] = b"\xe9" + struct.pack("<i", 0x1301 - 0x1211)
    img[0x1230:0x1235] = bytes.fromhex("b801000000")
    img[0x1235:0x123A] = b"\xe9" + struct.pack("<i", 0x1206 - 0x123A)
    img[0x1300:0x1304] = bytes.fromhex("4889d8c3")
    img[0x1400:0x140B] = bytes.fromhex("4885c0" "7405" "b802000000" "c3")  # test rax,rax ; je 0x140a ; | mov eax,2 ; ret
    img[0x1440:0x1446] = b"\xe8" + struct.pack("<i", 0x1300 - 0x1445) + b"\xc3"  # call G (may not return) ; | ret
    img[0x1460:0x1463] = bytes.fromhex("c3" "cc" "c3")  # ret ; int3 | ret
    img[0x1480:0x1486] = bytes.fromhex("4885c0" "741b" "c3")  # test rax,rax ; je 0x14a0 ; ret
    img[0x14A0:0x14A6] = bytes.fromhex("b805000000c3")  # mov eax,5 ; ret: an unchained entry only the `je` reaches
    img[0x14C0:0x14C5] = b"\xe9" + struct.pack("<i", 0x14E0 - 0x14C5)  # jmp 0x14e0: a tail call
    img[0x14E0] = 0xC3
    img[0x1500:0x150A] = bytes.fromhex("4885c0" "0f84") + struct.pack("<i", 0x11520 - 0x1509) + b"\xc3"  # je far ; ret
    img[0x11520] = 0xC3
    # A switch whose case blocks follow the first ret, as PES 0x1408653E0 (the table sits after the code, outside the range):
    # cmp edi,1 ; ja 0x161b ; lea rdx,[image] ; movsxd rax,edi ; mov ecx,[rdx+rax*4+0x1630] ; add rcx,rdx ; jmp rcx
    # 0x161b: xor eax,eax ; ret | case 0 at 0x161e: mov eax,7 ; ret | case 1 at 0x1624: mov eax,8 ; ret
    img[0x1600:0x162A] = (bytes.fromhex("83ff01" "7716" "488d15") + struct.pack("<i", -0x160C) +
                          bytes.fromhex("4863c7" "8b8c8230160000" "4801d1" "ffe1" "31c0c3"
                                        "b807000000c3" "b808000000c3"))
    struct.pack_into("<II", img, 0x1630, 0x161E, 0x1624)
    with open(path, "wb") as f:
        f.write(img)


def addrs(lines):
    return [a for a, _, _ in lines]


class SyntheticExtent(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pdata.KNOWN = frozenset()  # the synthetic image uses no ledger
        cls.dir = tempfile.TemporaryDirectory()
        cls.image = os.path.join(cls.dir.name, "img.bin")
        build_image(cls.image)
        cls.f = open(cls.image, "rb")
        cls.p = pdata.Pdata(cls.f)

    @classmethod
    def tearDownClass(cls):
        cls.f.close()
        cls.dir.cleanup()

    def test_extent_is_the_range_plus_its_chunks_with_contiguous_parts_joined(self):
        self.assertEqual(self.p.extent(H), [(H, H + 0x18), (C1, C1 + 0xA)])
        self.assertEqual(self.p.extent(G), [(G, G + 4)])

    def test_a_chunk_belongs_to_the_root_it_chains_to_and_is_no_function_start(self):
        for chunk_addr in (C1, C1 + 2, C2, C2 + 5 - 1):
            self.assertEqual(self.p.containing(chunk_addr), H)
        self.assertFalse(self.p.is_boundary(C1))
        self.assertFalse(self.p.is_boundary(C2))
        self.assertFalse(self.p.is_boundary(C2 + 2))
        self.assertTrue(self.p.is_boundary(H))
        self.assertTrue(self.p.is_boundary(G))
        self.assertIsNone(self.p.end_of(C1))
        self.assertIsNone(self.p.extent(C1))

    def test_the_generator_decode_is_the_extent_and_nothing_else(self):
        lines = xlate.capstone_decode(self.image, H)
        self.assertEqual([m for _, m, _ in lines], ["TEST", "JNE", "RET", "MOV", "RET", "MOV", "JMP"])
        self.assertEqual(addrs(lines), [H, H + 3, H + 5, H_ISLAND, H + 0xB, C1, C2])
        self.assertFalse(set(addrs(lines)) & set(GAP))

    def test_an_entry_that_starts_with_a_frame_continues_the_call_before_it(self):
        self.assertEqual(self.p.extent(BASE + 0x1700), [(BASE + 0x1700, BASE + 0x170F)])
        self.assertFalse(self.p.is_boundary(BASE + 0x170A))
        self.assertEqual([m for _, m, _ in xlate.capstone_decode(self.image, BASE + 0x1700)], ["SUB", "CALL", "NOP", "ADD", "RET"])
        self.assertTrue(self.p.is_boundary(BASE + 0x1445))  # after a call too, but without a frame: the call may not return

    def test_code_reached_only_from_a_chunk_is_decoded(self):
        self.assertIn(H_ISLAND, addrs(xlate.capstone_decode(self.image, H)))

    def test_the_closure_decode_agrees_and_a_jump_inside_the_extent_is_no_tail_callee(self):
        row = closure.ClosurePdata(self.f).decode_row(H, "t")
        self.assertEqual(row["size"], 7)
        self.assertEqual(row["callees"], {})

    def test_the_next_function_is_untouched(self):
        self.assertEqual([m for _, m, _ in xlate.capstone_decode(self.image, G)], ["MOV", "RET"])

    def test_switch_cases_past_the_first_ret_are_decoded_and_the_table_is_not(self):
        S = BASE + 0x1600
        self.assertEqual(addrs(xlate.capstone_decode(self.image, S)),
                         [S + o for o in (0, 3, 5, 0xC, 0xF, 0x16, 0x19, 0x1B, 0x1D, 0x1E, 0x23, 0x24, 0x29)])

    def test_the_classifier_walk_follows_the_chunks_and_stops_at_the_extent(self):
        AN.open_image(self.image)
        self.assertEqual([i.address for i in C.body(H)], [H, H + 3, H + 5, H_ISLAND, H + 0xB, C1, C2])
        self.assertEqual(C.body(C1), [])  # a chunk start is no function: nothing to classify
        self.assertEqual([i.address for i in C.body(G)], [G, G + 3])

    def test_an_entry_the_previous_one_falls_into_is_part_of_that_function(self):
        # 0x1400 ends in `je` (control flows on), and a second, unchained entry starts where it ends: one function,
        # as PES 0x140005530 / 0x140005549 (the first ends in `jl`; the second holds the rest of the body).
        F, F2 = BASE + 0x1400, BASE + 0x1405
        self.assertEqual(self.p.extent(F), [(F, F + 0xB)])
        self.assertFalse(self.p.is_boundary(F2))
        self.assertEqual(self.p.containing(F2 + 1), F)
        self.assertIsNone(self.p.extent(F2))
        self.assertEqual([m for _, m, _ in xlate.capstone_decode(self.image, F)], ["TEST", "JE", "MOV", "RET"])

    def test_an_entry_learned_to_be_a_function_leaves_the_one_that_runs_into_it(self):
        # What gen_translated --whole does when a call reaches such an entry: 0x140003A20, behind a `mov rsi, rsi` of padding.
        before, entry = BASE + 0x1400, BASE + 0x1405
        p = self.p
        self.assertEqual((p.is_boundary(entry), p.containing(entry)), (False, before))
        known = pdata.KNOWN
        try:
            pdata.KNOWN = pdata.known_starts() | {entry}
            p.forget_joins()
            self.assertEqual((p.is_boundary(entry), p.containing(entry)), (True, entry))
        finally:
            pdata.KNOWN = known
            p.forget_joins()
        self.assertFalse(p.is_boundary(entry))

    def test_an_entry_after_a_call_or_a_return_is_its_own_function(self):
        # A range ending in a call may end in a noreturn call, one ending in padding after a ret ends there.
        K, L, M, N = BASE + 0x1440, BASE + 0x1445, BASE + 0x1460, BASE + 0x1462
        for head, nxt in ((K, L), (M, N)):
            self.assertTrue(self.p.is_boundary(nxt))
            self.assertEqual(self.p.extent(head), [(head, nxt)])

    def test_an_unchained_entry_a_conditional_jump_lands_in_is_part_of_the_body(self):
        # PES 0x14008C980: `je 0x14008C9EA` / `jle 0x14008CA7D` into entries that follow its `ret`.
        X, Y = BASE + 0x1480, BASE + 0x14A0
        self.assertEqual(self.p.extent(X), [(X, X + 6), (Y, Y + 6)])
        self.assertEqual([m for _, m, _ in xlate.capstone_decode(self.image, X)], ["TEST", "JE", "RET", "MOV", "RET"])

    def test_a_jmp_to_another_entry_is_a_tail_call_not_part_of_the_body(self):
        # PES 0x14084DF20: its last instruction is `jmp 0x140857010`, another function.
        T2, Z = BASE + 0x14C0, BASE + 0x14E0
        self.assertEqual(self.p.extent(T2), [(T2, T2 + 5)])
        self.assertEqual([m for _, m, _ in xlate.capstone_decode(self.image, T2)], ["JMP"])
        self.assertTrue(self.p.is_boundary(Z))

    def test_an_entry_a_conditional_jump_reaches_far_away_is_not_absorbed(self):
        W, Far = BASE + 0x1500, BASE + 0x11520
        self.assertEqual(self.p.extent(W), [(W, W + 10)])
        self.assertTrue(self.p.is_boundary(Far))


@unittest.skipUnless(REAL, "PES_EXE not set")
class RealExtent(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pdata.KNOWN = None  # the ledger's function starts (tools/dev/ledger/universe.json)
        cls.f = open(REAL, "rb")
        cls.p = pdata.Pdata(cls.f)

    @classmethod
    def tearDownClass(cls):
        cls.f.close()

    def decode(self, va):
        return xlate.capstone_decode(REAL, va)

    def inside(self, va, a):
        return any(b <= a < e for b, e in self.p.extent(va))

    def test_0x14084DF20_does_not_run_past_its_end(self):
        va = 0x14084DF20
        lines = self.decode(va)
        self.assertEqual(self.p.extent(va), [(va, self.p.end_of(va))])
        self.assertTrue(all(self.inside(va, a) for a in addrs(lines)))
        self.assertNotIn(0x140850CA6, [int(o[0], 16) for _, m, o in lines
                                       if m.startswith("J") and o and o[0].startswith("0x")])

    def chained(self, va):
        """va heads a function with chunks (chained entries) and/or continuation entries."""
        chunks = sorted(c for c in self.p.root if self.p.containing(c) == va)
        self.assertTrue(chunks)
        self.assertGreater(self.p.extent(va)[-1][1], self.p.end_of(va))
        lines = self.decode(va)
        self.assertTrue(all(self.inside(va, a) for a in addrs(lines)))
        for c in chunks:
            self.assertIn(c, addrs(lines))  # every chunk is decoded from its first byte
            self.assertFalse(self.p.is_boundary(c))

    def test_0x140007130_decodes_its_chunks(self):
        # 0x140007140, which chains the chunks 0x1400071B9 and 0x1400071D0, continues 0x140007130 (ends in `je`).
        self.chained(0x140007130)
        self.assertFalse(self.p.is_boundary(0x140007140))

    def test_0x140010890_decodes_its_chunks(self):
        self.chained(0x140010890)

    def test_0x14002CF80_decodes_its_chunks(self):
        self.chained(0x14002CF80)

    def test_0x140005530_continues_into_the_entries_that_hold_the_rest_of_its_body(self):
        va = 0x140005530
        ext = self.p.extent(va)
        self.assertEqual(ext, [(va, 0x140005680)])  # entries 0x140005549 and 0x140005639 are its continuation
        self.assertFalse(self.p.is_boundary(0x140005549))
        self.assertFalse(self.p.is_boundary(0x140005639))
        lines = self.decode(va)
        self.assertIn(0x14000566F, addrs(lines))  # the target of its first `jle`, in the last entry

    def test_0x14008C980_absorbs_the_entries_its_conditional_jumps_reach_as_disjoint_ranges(self):
        # `je 0x14008C9EA` reaches the entry [0x14008C9EA, 0x14008CA6E), `jle 0x14008CA7D` one inside the joined run.
        va = 0x14008C980
        self.assertEqual(self.p.extent(va), [(va, 0x14008CA90)])
        self.assertIn(0x14008C9EA, addrs(self.decode(va)))

    def test_a_function_the_entry_before_it_falls_into_stays_a_function_when_the_ledger_knows_it(self):
        # 0x140016690 falls into 0x1400167D0 (the code before it ends in a conditional jump), but the ledger lists
        # 0x1400167D0 as a function (a recorded one, called at its entry): it is no continuation.
        self.assertTrue(self.p.is_boundary(0x1400167D0))
        self.assertEqual(self.p.extent(0x1400167D0)[0][0], 0x1400167D0)


if __name__ == "__main__":
    unittest.main()
