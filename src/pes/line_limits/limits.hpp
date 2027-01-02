// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::line_limits {

// A value above `limit` is drawn back towards it, the less the nearer the ball is to our end.
float DrawnBack(float value, float limit, float ball_up, float box_line, const Numbers& numbers = kPes);
// No farther from `place` than `far`.
float Within(float value, float place, float far);

}  // namespace pes::line_limits
