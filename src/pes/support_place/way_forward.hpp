// Is the way forward open for the man on the ball? (0x1405938A0, 0x1405A8290 ask.) He has to be moving within 60 degrees of the way of the attack, with
// nobody found 4.5 m ahead of him in a cone of 120 degrees. A dead ball about to be taken counts as open.
#pragma once
#include <cmath>

namespace pes::support_place {

inline constexpr float kSpaceAheadMetres = 4.5f, kSpaceConeDegrees = 120.0f, kGoingForwardDegrees = 60.0f;

// `moving` is the way he moves, `attack` the way of the attack, both in degrees.
inline bool GoesForward(float moving, float attack) {
  if (moving < 0)
    moving += 360.0f;
  else if (moving >= 360.0f)
    moving += -360.0f;
  float off = moving - attack;
  if (std::fabs(off) > 180.0f) off -= (off < 0 ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(off) >= kGoingForwardDegrees);
}

}  // namespace pes::support_place
