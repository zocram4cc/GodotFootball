// Between PES's match and chance.hpp.
#include "../pes_replace.hpp"
#include "chance.hpp"

namespace {

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// (teams, victim, offender) -> whether
void Chance(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // three registers and 0x30 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t victim = int32_t(s.gpr[RDX]), offender = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const bool stops = pes::foul_chance::StopsAChance(s, teams, victim, offender);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = stops;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B7390, Chance, 1, )
