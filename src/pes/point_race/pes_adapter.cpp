// Between PES's match and race.hpp.
#include <bit>

#include "../pes_replace.hpp"
#include "race.hpp"

namespace {

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// (teams, man, point) -> rate
void Race(PesState& s) {
  constexpr uint64_t kBelow = 0x118;  // eight registers and 0xD8 bytes
  const uint64_t teams = s.gpr[RCX], point = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const float rate = pes::point_race::Rate(s, teams, man, point);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(rate);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14059B630, Race, )
