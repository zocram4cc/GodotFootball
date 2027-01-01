// May this man be the one who runs onto the ball just played (0x140602B20's rules)? He must be the nearest to it of those who fit on his side of
// the man measured from. No address of PES's here. z across the pitch, metres.
#pragma once
#include <cmath>

namespace pes::chance_run {

inline constexpr float kTowardsGoal_deg = 28.0f;  // from where the ball goes to where it is, against straight ahead

// Not further out than the man measured from, and on the same side of him across the pitch as the ball.
inline bool OnBallsSideInside(float his_z, float from_z, float ball_z) {
  if (std::fabs(from_z) > std::fabs(his_z)) return false;
  const float ball = 0.0f > ball_z - from_z ? -1.0f : 1.0f;
  const float his = 0.0f > his_z - from_z ? -1.0f : 1.0f;
  return ball == his;
}

}  // namespace pes::chance_run
