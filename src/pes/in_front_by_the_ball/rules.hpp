// Is a man of one kind in front of goal with the ball near (0x1405948D0)? No address of PES's here.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::in_front_by_the_ball {

inline bool IsInFrontOfGoal(float forward, float x, float z, float box_line, float goal_area_half_width, const Numbers& n = kPes) {
  // A place that is no number passes both, as in PES.
  return !(box_line - n.short_of_the_box_line > forward * x) && !(std::fabs(z) > goal_area_half_width);
}

}  // namespace pes::in_front_by_the_ball
