#!/usr/bin/env python3
"""A `ret` of the packer's code that pops a word below the slot its function was entered with is a jump, wherever it leads: also to an address
that happens to lie behind a call instruction. pes_packed_ret (pes_dispatch.hpp) takes such an address for the return to C++ and leaves the
function in the middle, with rsp and the saved registers inside its frame.

Synthetic image: F saves a register and jumps with `push T; ret`, T behind the bytes of `call rax`. A second F reaches the same jump through
another piece G, which is entered deeper than F was: the depth that counts is F's, not the piece's.
usage: test_packed_depth.py   (harness Python: capstone; g++ on PATH)
"""
import os
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pdata  # noqa: E402
import test_extent as TE  # noqa: E402
import xlate  # noqa: E402

BASE = pdata.IMAGE_BASE
F, G, T, BACK = (BASE + at for at in (0x12000, 0x12100, 0x12200, 0x12300))  # F, G: leaves of the synthetic image, outside its .pdata
RT = os.path.join(HERE, "..", "..", "..", "src", "pes", "translated")
PUSH_RBX, PUSH_RCX, POP_RCX, RET = b"\x53", b"\x51", b"\x59", b"\xc3"
DONE = 0x77
MAIN = r"""
#include "pes_state.hpp"
#include "pes_dispatch.hpp"
#include <cstdio>
void pes_fn_%(f)X(PesState& s);
void pes_fn_%(g)X(PesState& s);
static void last_piece(PesState& s) { s.gpr[0] = %(done)d; s.gpr[4] += 8; }  // gives the saved register back and returns
PesDispatch pes_dispatch_lookup(uint64_t t) {
  return {t == %(t)dULL ? last_piece : t == %(g)dULL ? pes_fn_%(g)X : nullptr};
}
void pes_dispatch_missing(uint64_t t) { std::printf("missing %%llx\n", (unsigned long long)t); std::exit(3); }
void (*pes_dispatch_missing_handler)(uint64_t) = nullptr;
int main() {
  constexpr uint64_t kEntry = 0x10080, kCallRax = 0xD0FF;
  PesState s;
  s.mem.segs.push_back({0x10000, std::vector<uint8_t>(0x100, 0)});
  s.mem.segs.push_back({%(f)dULL, std::vector<uint8_t>(0x400, 0)});
  s.wr(%(t)dULL - 2, kCallRax, 2);
  s.wr(%(back)dULL - 2, kCallRax, 2);
  s.gpr[4] = kEntry;
  s.wr(kEntry, %(back)dULL, 8);
  pes_fn_%(f)X(s);
  std::printf("%%llx %%lld\n", (unsigned long long)s.gpr[0], (long long)(s.gpr[4] - kEntry));
}
"""


def jump_to(va):
    return b"\x48\xb8" + struct.pack("<Q", va) + b"\x50" + RET  # mov rax, va ; push rax ; ret


def run(f, g=RET):
    pdata.KNOWN = frozenset()
    saved = list(xlate.COMPUTED_RET_RANGES)
    xlate.COMPUTED_RET_RANGES[:] = [(F, BACK)]
    try:
        with tempfile.TemporaryDirectory() as d:
            img = os.path.join(d, "img.bin")
            TE.build_image(img)
            raw = bytearray(open(img, "rb").read())
            for va, code in ((F, f), (G, g)):
                raw[va - BASE:va - BASE + len(code)] = code
            open(img, "wb").write(raw)
            sources = [os.path.join(d, "m.cpp")]
            open(sources[0], "w").write(MAIN % {"f": F, "g": G, "t": T, "back": BACK, "done": DONE})
            for va in (F, G):
                src, why = xlate.translate_one(img, "", "0x%X" % va, set())
                assert src, why
                sources.append(os.path.join(d, "%X.cpp" % va))
                open(sources[-1], "w").write("\n".join(src) + "\n")
            exe = os.path.join(d, "t")
            built = subprocess.run(["g++", "-std=c++20", "-w", "-I", RT, "-o", exe] + sources, capture_output=True, text=True)
            assert built.returncode == 0, built.stderr[-2000:]
            return subprocess.run([exe], capture_output=True, text=True).stdout.split()
    finally:
        xlate.COMPUTED_RET_RANGES[:] = saved


class PackedDepth(unittest.TestCase):
    WHOLE = ["%x" % DONE, "0"]  # the last piece ran, and the return address is on top again

    def test_a_return_at_the_entry_slot_is_one(self):
        self.assertEqual(run(RET)[1], "0")

    def test_a_target_behind_a_call_instruction_is_still_a_jump_below_the_entry_slot(self):
        self.assertEqual(run(PUSH_RBX + jump_to(T)), self.WHOLE)

    def test_the_depth_is_the_functions_not_the_pieces(self):
        # G is entered 0x10 below F's slot, gives one register back and pushes its target into the very slot it was entered with.
        self.assertEqual(run(PUSH_RBX + PUSH_RCX + jump_to(G), POP_RCX + jump_to(T)), self.WHOLE)


if __name__ == "__main__":
    unittest.main()
