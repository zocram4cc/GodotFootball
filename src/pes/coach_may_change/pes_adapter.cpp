// Between PES's match and may.hpp.
#include "../pes_replace.hpp"
#include "may.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RSP = 4 };

// (bench) -> whether
void MayChange(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint64_t bench = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const bool may = pes::coach_may_change::May(s, bench);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140521000, MayChange, 1, )
