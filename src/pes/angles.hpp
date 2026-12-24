// Angles as PES reckons them, in degrees. Its bearings run from 0 to 360, but some of its sums end at 360 itself or below 0.
#pragma once
#include <cmath>

namespace pes {

inline float Wrapped(float bearing) {
  constexpr float kFullTurn = 360.0f;
  if (bearing < 0) return bearing + kFullTurn;
  return bearing >= kFullTurn ? bearing - kFullTurn : bearing;
}

inline float AngleBetween(float a, float b) {
  constexpr float kFullTurn = 360.0f, kHalfTurn = 180.0f;
  float angle = b - a;
  if (std::abs(angle) > kHalfTurn) angle -= angle < 0 ? -kFullTurn : kFullTurn;
  return std::abs(angle);
}

}  // namespace pes
