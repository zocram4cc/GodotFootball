// Would he turn the other way round? (0x140676F40 asks, at the end of a move.) The way his move turns him and the way it heads lie on different sides of the
// direction the play has for him, 30 to 150 degrees apart from it.
#pragma once
#include <cmath>

namespace pes::support_place {

// Into 0 to 360, and a difference into -180 to 180.
inline float Heading360(float degrees) {
  if (degrees < 0) return degrees + 360.0f;
  return degrees >= 360.0f ? degrees + -360.0f : degrees;
}
inline float Wrapped180(float difference) {
  if (std::fabs(difference) > 180.0f) difference -= (difference < 0 ? -1.0f : 1.0f) * 360.0f;
  return difference;
}
// `ahead` is where his move heads less the direction of the play; `body_to_move` what 0x14043A0A0 says from that direction to 0x140A58310's.
inline bool TurnsTheOtherWay(float ahead, float body_to_move) {
  const float apart = std::fabs(body_to_move);
  if (!(apart > 30.0f) || !(150.0f > apart)) return false;
  return (0 > ahead ? -1.0f : 1.0f) == (0 > body_to_move ? -1.0f : 1.0f);
}

}  // namespace pes::support_place
