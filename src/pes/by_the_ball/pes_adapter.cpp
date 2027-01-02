// Between PES's match and near.hpp.
#include "../pes_replace.hpp"
#include "near.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

// (asker, half only) -> whether
void ByTheBall(PesState& s) {
  constexpr uint64_t kBelow = 0x68;  // one register and 0x60 bytes
  const uint64_t asker = s.gpr[RCX];
  const bool half_only = uint8_t(s.gpr[RDX]) != 0;
  s.gpr[RSP] -= kBelow;
  const bool is = pes::by_the_ball::Is(s, asker, half_only);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(140A3A500, ByTheBall, 1, )
