// 0x140A79180: PES's rotation of a list of eight-byte entries, so that `middle` comes first (std::rotate, by three reversals).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

void Reverse(PesState& s, uint64_t first, uint64_t last) {
  while (first != last) {
    last -= 8;
    if (first == last) return;
    const uint64_t front = pes::At<uint64_t>(first), back = pes::At<uint64_t>(last);
    s.wr(first, back, 8);
    first += 8;
    s.wr(last, front, 8);
  }
}

// (the first, the one to come first, the end): where the former first now lies.
void Rotate(PesState& s) {
  const uint64_t first = s.gpr[RCX], middle = s.gpr[RDX], last = s.gpr[R8];
  Reverse(s, first, middle);
  Reverse(s, middle, last);
  Reverse(s, first, last);
  s.gpr[RAX] = first + uint64_t((int64_t(last - middle) >> 3) * 8);
}

}  // namespace

PES_REPLACE_ANSWERS(140A79180, Rotate, 8, {s.gpr[RCX], s.gpr[R8] - s.gpr[RCX]})
