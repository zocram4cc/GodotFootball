// May the man on the ball play a point? No farther than 28 m from where the ball is reckoned from, and he has to face that way (within 90 degrees);
// at a dead ball that is about to be taken he need not. Asked by three of PES's choices (0x1406718F0, 0x1406725F0, 0x140673AD0).
#pragma once
#include "support_place.hpp"

namespace pes::support_place {

// The way from `from` to `to` on the ground, degrees from 0 to 360. `radians(x, z)` is PES's.
template <typename Radians>
float BearingDegrees(const Point& from, const Point& to, Radians radians) {
  if (to.z == from.z && to.x == from.x) return 0;
  float angle = radians(to.x - from.x, to.z - from.z);
  if (angle < 0) angle += 6.2831854820251465f;
  return angle * 57.2957763671875f;
}

inline bool FacesEnough(float off_degrees) { return !(off_degrees > 90); }

inline bool WithinShortBall(const Point& from, const Point& to) {
  const float z = to.z - from.z, x = to.x - from.x;
  return !(z * z + x * x > 28.0f * 28.0f);
}

}  // namespace pes::support_place
