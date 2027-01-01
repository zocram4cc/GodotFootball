// 0x140521000: may the computer coach change its formation now? Asked by 0x1406006D0.
#pragma once
#include <cstdint>

#include "../carrier_man.hpp"

namespace pes::coach_may_change {

bool May(PesState& s, uint64_t bench);

}  // namespace pes::coach_may_change
