#!/usr/bin/env python3
"""test_check_calls.py: which arguments a translated function reads, and the calls by hand that leave one out. Exit 0 green, 1 red."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import check_calls  # noqa: E402

UNIT = """
void pes_fn_140000010(PesState& s) {
  s.push(s.gpr[9]);
  s.gpr[7] = (uint64_t)(s.gpr[8]);
  if (s.cond("a")) {
    s.gpr[2] = (uint64_t)(s.gpr[1]);
  }
  s.gpr[0] = (uint64_t)(s.gpr[2]);
}
void pes_fn_140000020(PesState& s) {
  s.gpr[9] = (s.gpr[9] & 0xFFFFFFFFFFFFFF00ULL) | ((uint64_t)(uint8_t)((1ULL)));
  { uint64_t _r = (uint64_t)(((uint64_t)(uint32_t)s.gpr[2])) ^ (uint64_t)(((uint64_t)(uint32_t)s.gpr[2])); s.gpr[2] = (uint64_t)(uint32_t)(_r); }
  s.setv(0, PES_SSE("mulss", s.v(0), s.v(3)));
  s.setv(1, PES_SSE("cvtss2sd", s.v(1), s.v(0)));
  { pes_fn_140000010(s); return; }
}
void pes_fn_140000030(PesState& s) {
  { s.gpr[4] -= 8; s.wr(s.gpr[4], 0x140000035ULL, 8); pes_fn_140000010(s.lend<0x10ULL, 0x10010ULL>()); s.gpr[4] += 8; }
  s.gpr[0] = (uint64_t)(s.gpr[9]);
}
"""


def main():
    failed = []

    def check(name, got, want):
        if got != want:
            failed.append("%s: %r, not %r" % (name, got, want))

    reads = check_calls.Reads(dict(check_calls.FUNCTION.findall(UNIT)))
    check("its own reads, not what it saves or has written", reads.of("140000010"), {("int", 0), ("int", 2)})
    check("what it hands on, not what it has cleared", reads.of("140000020"), {("int", 0), ("int", 2), ("float", 0), ("float", 3)})
    check("nothing behind its first call", reads.of("140000030"), {("int", 0), ("int", 2)})
    source = "\nx = Call<int>(s_, pes_fn_140000010, At(a, b), c);\ny = CallFromPesFrame(s, pes_fn_140000010, a, b, f({1, 2}));\n"
    check("the call that leaves one out", check_calls.short_calls([("f.cpp", source)], reads), [("f.cpp", 2, "140000010", 2, [(2, "int")])])
    print("\n".join(failed) or "ok")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
