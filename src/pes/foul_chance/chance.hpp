// 0x1405B7390: did a contact stop a chance? Asked by the referee's judgement (0x1405B7470, src/pes/foul).
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::foul_chance {

bool StopsAChance(PesState& s, uint64_t teams, int32_t victim, int32_t offender);

}  // namespace pes::foul_chance
