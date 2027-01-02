// PES's rule. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::own_lane {

// `place` is across the pitch as the team's shape has it, `direction` the way the team attacks, `spot` across the pitch.
bool IsInHisLane(float place, float direction, float spot, const Numbers& numbers = kPes);

}  // namespace pes::own_lane
