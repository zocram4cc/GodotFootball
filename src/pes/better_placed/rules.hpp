// The angle test: how far off the line from the ball to the own goal a direction is.
#pragma once
#include <cmath>

namespace pes::better_placed {

inline float Wrap(float angle) {
  if (!(0.0f > angle)) return angle >= 360.0f ? angle - 360.0f : angle;
  return angle + 360.0f;
}

// |the reverse of `direction`, off `line`|, both turns of PES's wrapping kept.
inline float OffTheLine(float direction, float line) {
  float off = Wrap(Wrap(direction + 180.0f)) - line;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  return std::fabs(off);
}

}  // namespace pes::better_placed
