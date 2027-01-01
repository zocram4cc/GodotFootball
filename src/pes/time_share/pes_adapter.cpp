// Between PES's match and share.hpp.
#include "../pes_replace.hpp"
#include "share.hpp"

namespace {

enum Register { RCX = 1, RDX = 2, RSP = 4 };

// (record, which)
void Shares(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // three registers and 0x70 bytes
  const uint64_t record = s.gpr[RCX];
  const int32_t which = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  pes::time_share::Write(s, record, which);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14092AD40, Shares, {s.gpr[RCX] + pes::time_share::kShares, pes::time_share::kCount})
