// Angles as this function takes them. Float operations are in PES's order.
#pragma once
#include <cmath>

namespace pes::lead_place {

inline float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }

// A difference of two directions, the short way round.
inline float ShortWay(float difference) {
  if (std::fabs(difference) > 180.0f) difference -= Sign(difference) * 360.0f;
  return difference;
}

// Into 0 to 360, one turn at most.
inline float Wrap(float angle) {
  if (!(0.0f > angle)) return angle >= 360.0f ? angle - 360.0f : angle;
  return angle + 360.0f;
}

}  // namespace pes::lead_place
