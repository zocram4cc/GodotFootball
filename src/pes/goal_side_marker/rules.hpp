// Is he marked from the goal side, away from a ball played deep (0x140644FE0)? The questions. No address of PES's here.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::goal_side_marker {

inline bool IsTheBallDeep(float forward, float ball_x, float box_line, const Numbers& n = kPes) {
  return !(box_line + n.ball_past_the_box_line > forward * ball_x);
}

inline bool IsCloseToABallInTheMiddle(float ball_z, float his_z, float box_half_width, const Numbers& n = kPes) {
  return box_half_width > std::fabs(ball_z) && n.across_in_the_box > std::fabs(his_z - ball_z);
}

inline float SideOfTheWay(float turn) { return 0.0f > turn ? -1.0f : 1.0f; }

// Of a man still short of the goal area: the opponent and the ball lie to the same side of the way of the attack, the opponent far off it.
inline bool IsTheOpponentBetweenHimAndTheBall(float turn_to_opponent, float turn_to_ball, const Numbers& n = kPes) {
  return SideOfTheWay(turn_to_opponent) == SideOfTheWay(turn_to_ball) && std::fabs(turn_to_opponent) > n.opponent_off_on_the_ball_side;
}

// Of a man past the box line, outside the posts: is he on the ball's side of the pitch, where the opponent's place is asked?
inline bool IsOutsideThePostsOnTheBallSide(float forward, float his_x, float his_z, float ball_z, float box_line, float goal_half_width,
                                           const Numbers& n = kPes) {
  if (box_line + n.past_the_box_line > forward * his_x) return false;
  if (std::fabs(his_z) <= goal_half_width) return false;
  return SideOfTheWay(his_z) == SideOfTheWay(ball_z);
}

}  // namespace pes::goal_side_marker
