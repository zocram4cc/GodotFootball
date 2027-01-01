// What a spot is worth by 0x14061A400, one rule each.
#pragma once

#include "numbers.hpp"

namespace pes::spot_worth {

// 0 to 100: near the place is best.
float Nearness(float distance_m);
// 0 to 100: on the wanted direction is best. Both headings in degrees.
float Direction(float heading_deg, float wanted_deg);

}  // namespace pes::spot_worth
