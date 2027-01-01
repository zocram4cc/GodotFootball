// What 0x1406177B0 tests, one rule each.
#pragma once

#include "numbers.hpp"

namespace pes::goes_near_ball {

bool NearTheBall(float dx, float dz);
// speed as PES gives it, frames_a_second the logic rate.
bool Running(float speed, float frames_a_second);
bool TurnedOff(float turn_deg);
bool InsideWidth(float z, float width_figure_m);

}  // namespace pes::goes_near_ball
