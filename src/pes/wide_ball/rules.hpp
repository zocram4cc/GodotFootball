// The rules of 0x140644B80, each named after what it tests. Distances in metres; x towards their goal.
#pragma once

#include "numbers.hpp"

namespace pes::wide_ball {

inline bool NearTheirBox(float box_line, float towards_their_goal) { return !(box_line - kNumbers.short_of_box_m > towards_their_goal); }
inline bool BallIsWide(float box_half_width, float ball_off_middle) { return !(box_half_width + kNumbers.outside_box_m > ball_off_middle); }

}  // namespace pes::wide_ball
