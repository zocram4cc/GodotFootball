// The turn from one angle to another, the short way round (0x1405AEF10).
#pragma once

#include "numbers.hpp"

namespace pes::turn_between {

float ShortTurn_deg(float from, float to, const Numbers& numbers);

}  // namespace pes::turn_between
