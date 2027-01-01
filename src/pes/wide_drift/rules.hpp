// The weights of the drift, each 0 to 1. Float operations are in PES's order.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::wide_drift {

// 0 when the ball is not wide enough: nothing is done.
inline float BallWide(float off_middle) {
  const Numbers& n = kNumbers;
  if (n.ball_wide_from_m >= off_middle) return 0.0f;
  return off_middle >= n.ball_wide_full_m ? 1.0f : (off_middle - n.ball_wide_from_m) / (n.ball_wide_full_m - n.ball_wide_from_m);
}

// 0 when he is too far from his held point: nothing is done.
inline float NearHeldPoint(float distance) {
  if (kNumbers.off_place_full_m >= distance) return 1.0f;
  return distance >= kNumbers.off_place_none_m ? 0.0f : (distance - kNumbers.off_place_none_m) * -0.125f;
}

inline float ManAngle(float off) {
  if (kNumbers.man_angle_full_deg >= off) return 1.0f;
  return off >= kNumbers.man_angle_none_deg ? 0.0f : (off - kNumbers.man_angle_none_deg) / -20.0f;
}

inline float PlaceAngle(float off) {
  if (0.0f >= off) return 1.0f;
  return off >= kNumbers.place_angle_none_deg ? 0.0f : (off - kNumbers.place_angle_none_deg) / -90.0f;
}

}  // namespace pes::wide_drift
