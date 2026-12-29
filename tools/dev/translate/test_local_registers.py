#!/usr/bin/env python3
"""The form with a function's registers as its own locals (xlate.py --locals, pes_regs.hpp) leaves what the plain form leaves: every
register, every flag and every byte of memory, the stack's included.

The functions are assembled into a synthetic PE image, and they break the Windows x64 rule as PES's do: the caller keeps r10 and xmm4
over a call, its callee reads and changes r10 and leaves a carry the caller reads, and the call through memory and the tail jump go on
in what the callee left. A second callee shifts by a count of 0, which writes no flag, and then reads the carry: it is the one its caller
set before the call. Each form is translated, compiled with clang++ and run from the same state.
Usage: GF_DIFF_PYTHON=<venv python> python3 test_local_registers.py
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
RUNTIME = os.path.join(HERE, "..", "..", "..", "src", "pes", "translated")
sys.path.insert(0, HERE)
import pdata  # noqa: E402
pdata.KNOWN = frozenset()  # the synthetic image uses no ledger
import regsets  # noqa: E402
import xlate  # noqa: E402

BASE = pdata.IMAGE_BASE
FN, CALLEE, TAIL, VIRTUAL, RESTORES, READS, SHIFTS = (BASE + 0x1000 + 0x100 * i for i in range(7))
FUNCTIONS = (FN, CALLEE, TAIL, VIRTUAL, RESTORES, READS, SHIFTS)
UNWIND = 0x600

# rcx: a buffer of 0x60 bytes (four numbers, two vectors, the results, at +0x50 the address of VIRTUAL); edx: how many numbers.
SOURCE = """
.intel_syntax noprefix
start:
  push rbx
  push rsi
  sub rsp, 0x28
  mov rsi, rcx
  mov ebx, edx
  xor eax, eax
next:
  add eax, dword ptr [rsi + rbx*4 - 4]
  dec ebx
  jne next
  mov dword ptr [rsi + 0x40], eax
  movaps xmm4, xmmword ptr [rsi + 0x10]
  mov r10d, eax
  mov rcx, rsi
  call start + 0x100
  addps xmm4, xmm0
  movaps xmmword ptr [rsi + 0x20], xmm4
  setc byte ptr [rsi + 0x48]
  mov dword ptr [rsi + 0x44], r10d
  mov rcx, rsi
  call start + 0x400
  mov r11d, 0x77
  mov r9d, 0x11
  call start + 0x100
  mov dword ptr [rsi + 0x58], r11d
  mov dword ptr [rsi + 0x30], r9d
  stc
  call start + 0x600
  setc byte ptr [rsi + 0x49]
  mov rcx, rsi
  call qword ptr [rsi + 0x50]
  add rsp, 0x28
  pop rsi
  pop rbx
  jmp start + 0x200
  .org start + 0x100, 0xcc
  movups xmm0, xmmword ptr [rcx + 0x10]
  mulps xmm0, xmm0
  add r10d, 7
  test rcx, rcx
  jnz past
  mov r11d, 5
past:
  jz over
  mov r9d, 9
over:
  mov edx, 3
  cmp edx, r10d
  ret
  .org start + 0x200, 0xcc
  mov eax, dword ptr [rcx + 0x40]
  inc rax
  ret
  .org start + 0x300, 0xcc
  push rbx
  mov rbx, rcx
  mov dword ptr [rbx + 0x4c], 99
  pop rbx
  ret
  .org start + 0x400, 0xcc
  mov r8, rsi
  mov esi, 1234
  call start + 0x500
  mov rsi, r8
  mov dword ptr [rcx + 0x5c], eax
  ret
  .org start + 0x500, 0xcc
  mov eax, esi
  ret
  .org start + 0x600, 0xcc
  mov ecx, 0
  shl edx, cl
  setc byte ptr [rsi + 0x4a]
  ret
  .org start + 0x700, 0xcc
"""

# Both memory forms of the program's two worlds see one address space: every address is itself, as in pes_match.
MAIN = """
#include <sys/mman.h>
#include <cstdio>
#include "pes_dispatch.hpp"
%(declarations)s
PesDispatch pes_dispatch_lookup(uint64_t t) {
  switch (t) {%(cases)s}
  return {nullptr};
}
void pes_dispatch_missing(uint64_t t) { std::printf("missing %%llx\\n", (unsigned long long)t); std::abort(); }
int main() {
  uint8_t* const at = (uint8_t*)mmap((void*)0x200000000, 0x10000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
  if (at != (uint8_t*)0x200000000) return 2;
  const uint32_t numbers[4] = {3, 5, 7, 11};
  const float vector[4] = {1.5f, -2.0f, 0.25f, 8.0f};
  const uint64_t called = 0x%(virtual)XULL;
  std::memcpy(at, numbers, sizeof numbers);
  std::memcpy(at + 0x10, vector, sizeof vector);
  std::memcpy(at + 0x50, &called, sizeof called);
  PesState s;
  s.mem.flat = (uint8_t*)1;
  s.mem.flat_base = 1;
  s.mem.flat_size = ~0ULL >> 1;
  for (int i = 0; i < 16; ++i) s.gpr[i] = 0x1111111111111111ULL * i, s.xmm[i][0] = 0x0101010101010101ULL * i, s.xmm[i][1] = ~s.xmm[i][0];
  s.zf = s.sf = s.of = s.pf = true;
  s.gpr[1] = (uint64_t)at;
  s.gpr[2] = 4;
  s.gpr[4] = (uint64_t)at + 0x8000 - 8;
  pes_fn_%(entry)X(s);
  for (int i = 0; i < 16; ++i) std::printf("r%%d %%llx xmm %%llx %%llx\\n", i, (unsigned long long)s.gpr[i], (unsigned long long)s.xmm[i][1], (unsigned long long)s.xmm[i][0]);
  std::printf("flags %%d%%d%%d%%d%%d\\n", s.zf, s.pf, s.cf, s.sf, s.of);
  for (unsigned o = 0; o < 0x60; o += 4) std::printf("+%%x %%08x\\n", o, *(uint32_t*)(at + o));
  for (unsigned o = 0x7F80; o < 0x8000; o += 8) std::printf("stack %%x %%llx\\n", o, (unsigned long long)*(uint64_t*)(at + o));
}
"""


def assemble(directory):
    source, obj, raw = (os.path.join(directory, n) for n in ("code.s", "code.o", "code.bin"))
    with open(source, "w") as f:
        f.write(SOURCE)
    subprocess.run(["clang", "-c", "-o", obj, source], check=True)
    subprocess.run(["objcopy", "-O", "binary", "-j", ".text", obj, raw], check=True)
    with open(raw, "rb") as f:
        return f.read()


def build_image(path, code):
    img = bytearray(0x40000)
    struct.pack_into("<I", img, 0x3C, 0x80)
    img[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", img, 0x84, 0x8664, 0, 0, 0, 0, 240, 0)
    ends = [code.index(b"\xcc", va - FN) if b"\xcc" in code[va - FN:va - FN + 0x100] else va - FN + 0x100 for va in FUNCTIONS]
    struct.pack_into("<II", img, 0x98 + 112 + 24, 0x400, 12 * len(FUNCTIONS))
    for i, (va, end) in enumerate(zip(FUNCTIONS, ends)):  # one UNWIND_INFO each: entries that share one are chunks of one function
        struct.pack_into("<III", img, 0x400 + 12 * i, va - BASE, FN - BASE + end, UNWIND + 8 * i)
        img[UNWIND + 8 * i:UNWIND + 8 * i + 4] = bytes([0x01, 0, 0, 0])
    img[FN - BASE:FN - BASE + len(code)] = code
    with open(path, "wb") as f:
        f.write(img)


class LocalRegisters(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.mkdtemp()
        cls.image = os.path.join(cls.dir, "img.bin")
        build_image(cls.image, assemble(cls.dir))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dir)

    def run_form(self, name, locals_form, flags=(), sets=False):
        """What the program of one form prints: the machine and its memory after FN."""
        pilot = {"0x%X" % va for va in FUNCTIONS}
        sources, texts = [], {}
        for va in FUNCTIONS:
            text, why = xlate.translate_one(self.image, "", "0x%X" % va, pilot, locals_form=locals_form)
            self.assertEqual(why, [])
            texts[va] = "\n".join(text)
        if sets:
            found = regsets.summaries({va: xlate.FACTS[va] for va in FUNCTIONS})
            texts = {va: regsets.narrow(text, found) for va, text in texts.items()}
            self.assertIn("s.lend<0x", texts[FN])
        for va in FUNCTIONS:
            sources.append(os.path.join(self.dir, "%s_%X.cpp" % (name, va)))
            with open(sources[-1], "w") as f:
                f.write(texts[va])
        sources.append(os.path.join(self.dir, name + "_main.cpp"))
        with open(sources[-1], "w") as f:
            f.write(MAIN % {"declarations": "".join("void pes_fn_%X(PesState&);\n" % va for va in FUNCTIONS),
                            "cases": "".join(" case 0x%XULL: return {pes_fn_%X};" % (va, va) for va in FUNCTIONS),
                            "virtual": VIRTUAL, "entry": FN})
        program = os.path.join(self.dir, name)
        subprocess.run(["clang++", "-std=c++20", "-O2", "-w", "-I" + RUNTIME, *flags, *sources, "-o", program], check=True)
        return subprocess.run([program], capture_output=True, text=True, check=True).stdout.splitlines()

    def test_the_local_forms_leave_what_the_plain_form_leaves(self):
        plain = self.run_form("plain", False)
        self.assertIn("+40 0000001a", plain)  # 3 + 5 + 7 + 11: the program ran
        self.assertIn("+44 00000021", plain)  # r10 as the callee left it
        self.assertIn("+4c 00000063", plain)  # the call through memory arrived
        self.assertEqual(self.run_form("locals", True), plain)
        self.assertEqual(self.run_form("identity", True, ["-DPES_IDENTITY_MEMORY"]), plain)
        self.assertIn("+58 00000077", plain)  # r11 as set before a call that writes it on a path not taken
        self.assertIn("+5c 000004d2", plain)  # what the callee read
        self.assertIn("+30 00000009", plain)  # what the callee wrote on the path it took only
        self.assertEqual(self.run_form("sets", True, ["-DPES_IDENTITY_MEMORY"], sets=True), plain)
        self.assertEqual(self.run_form("poison", True, ["-DPES_IDENTITY_MEMORY", "-DPES_REGS_POISON"], sets=True), plain)


if __name__ == "__main__":
    unittest.main()
