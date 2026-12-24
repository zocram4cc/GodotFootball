#!/usr/bin/env python3
"""Instruction forms a compiler hardly writes and the packer may: insn_check.py samples the game's own code only, so nothing compares them with
the CPU. The expected values are the processor manual's. Each case is built with g++ (insn_check.py's compiler) and clang++ (the layer's): a
rule that leans on the order C++ evaluates arguments in can be right with one of them only. Synthetic image, no game bytes.

usage: test_packer_forms.py   (harness Python: capstone; g++, clang++, as and objcopy on PATH)
"""
import os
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
F = BASE + 0x12000  # a leaf of the synthetic image, outside its .pdata
RT = os.path.join(HERE, "..", "..", "..", "src", "pes", "translated")
CELL, RDI, RSI = 0x10000, 0x1111, 0x2222  # r9 holds CELL's address
MAIN = r"""
#include "pes_state.hpp"
#include <cstdio>
void pes_fn_%(f)X(PesState& s);
int main() {
  constexpr uint64_t kEntry = 0x10080;
  PesState s;
  s.mem.segs.push_back({%(cell)d, std::vector<uint8_t>(0x100, 0)});
  s.gpr[4] = kEntry; s.gpr[7] = %(rdi)d; s.gpr[6] = %(rsi)d; s.gpr[9] = %(cell)d;
  pes_fn_%(f)X(s);
  std::printf("%%lld %%lld %%lld %%lld\n", (long long)s.gpr[0], (long long)s.gpr[1], (long long)s.rd(%(cell)d, 8), (long long)(s.gpr[4] - kEntry));
}
"""


def run(asm, cxx):
    """(rax, rcx, the cell, how far rsp moved) after the snippet; a translated function leaves its return address on top."""
    pdata.KNOWN = frozenset()
    with tempfile.TemporaryDirectory() as d:
        path = lambda name: os.path.join(d, name)
        open(path("f.s"), "w").write(".intel_syntax noprefix\n.text\n%s\n" % asm)
        subprocess.run(["as", "-o", path("f.o"), path("f.s")], check=True)
        subprocess.run(["objcopy", "-O", "binary", "-j", ".text", path("f.o"), path("f.bin")], check=True)
        code = open(path("f.bin"), "rb").read()
        TE.build_image(path("img.bin"))
        raw = bytearray(open(path("img.bin"), "rb").read())
        raw[F - BASE:F - BASE + len(code)] = code
        open(path("img.bin"), "wb").write(raw)
        src, why = xlate.translate_one(path("img.bin"), "", "0x%X" % F, set())
        assert src, why
        # `pes_dispatch_missing` is declared by the text and never called here.
        open(path("f.cpp"), "w").write("\n".join(src) + "\n")
        open(path("m.cpp"), "w").write(MAIN % {"f": F, "cell": CELL, "rdi": RDI, "rsi": RSI})
        built = subprocess.run([cxx, "-std=c++20", "-O1", "-w", "-I", RT, "-o", path("t"), path("m.cpp"), path("f.cpp")], capture_output=True, text=True)
        assert built.returncode == 0, built.stderr[-2000:]
        return tuple(int(x) for x in subprocess.run([path("t")], capture_output=True, text=True, check=True).stdout.split())


class PackerForms(unittest.TestCase):
    def check(self, asm, want):
        for cxx in ("g++", "clang++"):
            with self.subTest(cxx=cxx):
                self.assertEqual(run(asm, cxx), want)

    def test_xadd_writes_where_its_address_register_pointed_before(self):
        self.check("mov [r9], rdi\nmov rax, r9\nxadd [rax], rax\nret", (RDI, 0, RDI + CELL, 0))

    def test_pop_into_the_stack_takes_the_address_after_rsp_has_moved(self):
        self.check("push rdi\npush rdi\npush rsi\npop qword ptr [rsp + 8]\npop rcx\npop rax\nret", (RSI, RDI, 0, 0))

    def test_push_of_a_stack_slot_reads_it_before_rsp_moves(self):
        self.check("push rdi\npush rsi\npush qword ptr [rsp + 8]\npop rax\npop rcx\npop rcx\nret", (RDI, RDI, 0, 0))

    def test_xchg_with_the_stack_pointer_as_the_address(self):
        self.check("mov [r9], rdi\nmov rax, r9\nxchg [rax], rax\nret", (RDI, 0, CELL, 0))

    def test_ret_with_a_count_drops_the_arguments(self):
        self.check("ret 8", (0, 0, 0, 8))


if __name__ == "__main__":
    unittest.main()
