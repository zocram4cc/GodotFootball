// Angles as PES reckons them, in degrees. Its bearings run from 0 to 360, but some of its sums end at 360 itself or below 0.
#pragma once
#include <cmath>

namespace pes {

inline float Wrapped(float bearing) {
  constexpr float kFullTurn = 360.0f;
  if (bearing < 0) return bearing + kFullTurn;
  return bearing >= kFullTurn ? bearing - kFullTurn : bearing;
}

// To between -180 and 180.
inline float Signed(float angle) {
  constexpr float kFullTurn = 360.0f, kHalfTurn = 180.0f;
  return std::abs(angle) > kHalfTurn ? angle - (angle < 0 ? -kFullTurn : kFullTurn) : angle;
}

// PES's 0x14043A0A0.
inline float TurnFromTo(float from, float to) { return Signed(Wrapped(to) - Wrapped(from)); }

inline float AngleBetween(float a, float b) { return std::abs(Signed(b - a)); }

}  // namespace pes
