// The gate 0x140595AB0: counts of his side, the ball's last event, and where he and the ball are. No address of PES's here.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::near_the_ball_gate {

// PES asks its side for three counts; any but "none of the first and none of the other two" opens the gate at once.
inline bool IsOpenByTheCounts(int first, int second, int third) { return first <= 0 || second > 0 || third > 0; }

inline bool IsNearTheBall(float forward, float his_x, float ball_x, float squared_distance, bool checked, const Numbers& n = kPes) {
  if (!(forward * his_x > (forward * n.behind_the_ball + ball_x) * forward)) return false;
  return (checked ? n.near_squared_checked : n.near_squared) > squared_distance;
}

inline bool IsTheBallInTheBox(float forward, float ball_x, float ball_z, float box_line, float box_half_width) {
  return forward * ball_x > box_line && box_half_width > std::fabs(ball_z);
}

}  // namespace pes::near_the_ball_gate
