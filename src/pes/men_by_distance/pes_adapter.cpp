// Between PES's match and men.hpp.
#include "../pes_replace.hpp"
#include "men.hpp"

namespace {

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// (list out, side, point)
void ByDistance(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // five registers and 0x60 bytes
  auto& list = pes::At<pes::men_by_distance::List>(s.gpr[RCX]);
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint64_t point = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  pes::men_by_distance::Fill(s, list, side, point);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14063C670, ByDistance, {s.gpr[RCX], sizeof(pes::men_by_distance::List)})
