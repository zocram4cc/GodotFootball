// The small sums of 0x140526430.
#pragma once

#include <cmath>

namespace pes::goal_side {

// One turn added or taken
inline float Positive(float degrees, float full) {
  if (0.0f > degrees) return degrees + full;
  if (degrees >= full) return degrees - full;
  return degrees;
}
// The size of the angle between two of [0, 360)
inline float Between(float a, float b, float half, float full) {
  float d = a - b;
  if (std::fabs(d) > half) d -= (0.0f > d ? -1.0f : 1.0f) * full;
  return std::fabs(d);
}
// 1 up to `full_m`, 0 from `none_m`
inline float Closeness(float distance, float full_m, float none_m) {
  if (full_m >= distance) return 1.0f;
  if (distance >= none_m) return 0.0f;
  return (distance - none_m) * -1.0f;
}

}  // namespace pes::goal_side
