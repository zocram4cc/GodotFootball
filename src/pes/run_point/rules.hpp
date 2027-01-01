// The sums of the run filter (0x140664EE0): may a man be sent to this point? The order of its checks is in pes_adapter.cpp.
#pragma once
#include <cmath>

namespace pes::run_point {

inline constexpr float kMostAsideOfTheBall = 48.0f;  // m, across the pitch, point from ball
inline constexpr float kMostOffTheAttack = 90.0f;    // degrees: a run never goes backwards
inline constexpr float kAsideWhenSet3 = 7.5f;        // m, while 0x140A3E190 answers 3 (OPEN)
inline constexpr float kLaneDegrees = 19.0f, kLaneBeyondPoint = 1.5f, kLaneClose = 10.24000072479248f /* 3.2 m squared */;

// Degrees into 0 to 360.
inline float Circle(float degrees) {
  if (degrees < 0) return degrees + 360.0f;
  if (degrees >= 360.0f) return degrees - 360.0f;
  return degrees;
}
// A difference of two such headings into -180 to 180.
inline float Signed(float difference) {
  if (std::fabs(difference) > 180.0f) difference -= (difference < 0 ? -1.0f : 1.0f) * 360.0f;
  return difference;
}

// The ball is wide (beyond the box's half width) and a check of 0x140643A30 holds: a point no farther out than `wide_line` or 12 m or more across from the
// ball passes. Else the ball must not be wider than the man or the point, and the point at least 3.5 m across from it.
inline bool PointBesideAWideBall(float point_z, float ball_z, float own_z, float wide_line) {
  const float point = std::fabs(point_z);
  if (!(point > wide_line)) return true;
  const float across = std::fabs(point_z - ball_z);
  if (!(12.0f > across)) return true;
  const float ball = std::fabs(ball_z);
  return !(ball > std::fabs(own_z)) && !(ball > point) && !(3.5f > across);
}

// How much of a man of that ability (0 to 2, more counts as 2) counts: 0, a half, 1.
inline float PasserWeight(int ability) { return ability < 2 ? float(ability) * 0.5f : 1.0f; }

// 1 while he hardly moves (5 and below), 0 at speed (15 and above); PES's squares are compared. `slow` and `fast` are 0x1404C8DC0 of 5 and 15.
inline float Slowness(float speed_squared, float slow, float fast) {
  if (slow >= speed_squared) return 1.0f;
  if (speed_squared >= fast) return 0.0f;
  return (speed_squared - fast) / (slow - fast);
}

// 0x140670A10. The ball is wide (beyond `goal_half_width`) and less than 6 m short of `pitch_line`, towards the goal he attacks: a man no more than 7 m
// wider than the ball may then run to a wide point on the ball's side only if it is less wide than the ball.
inline bool NotOutsideAWideBallAtTheEnd(float point_z, float own_z, float ball_ahead, float ball_z, float goal_half_width, float pitch_line) {
  const float point = std::fabs(point_z), ball = std::fabs(ball_z);
  if (!(goal_half_width <= point)) return true;
  if (pitch_line - 6.0f > ball_ahead || goal_half_width > ball || std::fabs(own_z) > ball + 7.0f) return true;
  if ((0 <= point_z ? 1.0f : -1.0f) != (0 > ball_z ? -1.0f : 1.0f)) return true;
  return ball > point;
}

}  // namespace pes::run_point
