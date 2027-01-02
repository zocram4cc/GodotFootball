// He turns the ball across the run of the opponent nearest it (0x14212D180): the questions. No address of PES's here.
#pragma once
#include "numbers.hpp"

namespace pes::carrier_cross_behind {

inline bool IsTheOpponentOnTheBall(float opponent_to_ball_squared, float off_his_course, float his_to_ball_squared, const Numbers& n = kPes) {
  if (opponent_to_ball_squared > n.ball_of_opponent_squared || off_his_course > n.opponent_off_course) return false;
  return !(his_to_ball_squared > opponent_to_ball_squared) && !(his_to_ball_squared > n.ball_of_him_squared);
}

inline bool IsBesideHisCourse(float off_his_course, const Numbers& n = kPes) {
  return !(n.aside_least > off_his_course) && !(n.aside_most <= off_his_course);
}

// The bearing he takes the ball on: a little to the side of the bearing from the ball to the opponent that his own run already points. PES does not wrap it.
inline float PastTheOpponent(float bearing_to_him, float his_run_off_the_ball_way, const Numbers& n = kPes) {
  return (0.0f > his_run_off_the_ball_way ? -1.0f : 1.0f) * n.past_him + bearing_to_him;
}

}  // namespace pes::carrier_cross_behind
