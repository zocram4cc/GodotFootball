// Angles in degrees, as PES wraps them.
#pragma once
#include <cmath>

namespace pes::contest_ball {

inline float OnCircle(float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a + -360.0f : a; }
// The shorter way round of a difference of two angles on the circle.
inline float Short(float d) {
  if (!(std::fabs(d) <= 180.0f)) d -= (0.0f > d ? -1.0f : 1.0f) * 360.0f;
  return d;
}
inline float Flat(float dx, float dz) { return std::sqrt(dz * dz + dx * dx); }
// 1 at no time done, 0 when done.
inline float Left(float done, float all) {
  if (!(0.0f < done)) return 1.0f;
  if (!(done < all)) return 0.0f;
  return (done - all) / (0.0f - all);
}

}  // namespace pes::contest_ball
