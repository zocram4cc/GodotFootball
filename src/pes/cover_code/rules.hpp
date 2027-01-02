// What 0x14062D350 tests, one rule each. "Forward" is the team's direction, +1 or -1.
#pragma once

#include "numbers.hpp"

namespace pes::cover_code {

// 0 to 3: at or beyond the first of the side's three across-figures, the second, the third, or short of it. All are figures along the pitch.
int BallStretch(float ball_x, float forward, float first, float second, float third);
// With the next man of the code past the ball by `past`: is the code given up?
bool TooFarPast(float man_forward, float ball_forward);
float LineMargin(bool flag);

}  // namespace pes::cover_code
