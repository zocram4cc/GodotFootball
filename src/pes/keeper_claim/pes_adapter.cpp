// Between PES's match and claim.hpp.
#include "../pes_replace.hpp"
#include "claim.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The arguments beyond the fourth sit above the return address and the four home slots.
uint64_t Stacked(PesState& s, int nth) { return s.rd(s.gpr[RSP] + 0x28 + 8 * uint64_t(nth - 5), 8); }

// (called, result, query, frames, runs, at, lead, asker, from, facing, high) -> whether
void Claim(PesState& s) {
  constexpr uint64_t kBelow = 0xF8;  // seven registers and 0xC0 bytes
  const pes::keeper_claim::Asked ask{s.gpr[RCX],      s.gpr[RDX],      s.gpr[R8],       s.gpr[R9],       Stacked(s, 5),  Stacked(s, 6),
                                     int32_t(Stacked(s, 7)), Stacked(s, 8), Stacked(s, 9), Stacked(s, 10), Stacked(s, 11), s.gpr[RSP] + 0x40};
  s.gpr[RSP] -= kBelow;
  const bool gets = pes::keeper_claim::Gets(s, ask);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = gets;
}

}  // namespace

PES_REPLACE_ANSWERS(140587100, Claim, 1, {s.gpr[RCX], 1}, {s.gpr[R8] + 0x44, 0x36}, {s.gpr[R9], 4}, {Stacked(s, 5), 1}, {Stacked(s, 11), 4}, {s.gpr[RSP] + 0x40, 4})
