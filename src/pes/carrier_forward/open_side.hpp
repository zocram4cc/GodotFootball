// Is the place of a team mate's on the side the carrier may pass to (0x142124CC0's rules)? No address of PES's here. Degrees; metres squared.
#pragma once
#include <cmath>

namespace pes::carrier_forward {

inline constexpr float kNearest_m = 6.0f, kNearestWhenAsked_m = 3.0f, kFarthestSquared = 2025.0f;
inline constexpr float kPositiveSideMost = 115.0f, kTurnMost = 90.0f, kWithin = 30.0f;

// A difference of bearings brought back within half a turn.
inline float Within180(float a) {
  if (std::fabs(a) > 180.0f) a -= (0.0f > a ? -1.0f : 1.0f) * 360.0f;
  return a;
}
// How far the carrier's heading is turned towards the other bearing before the mate's place is held against it: to that side by at most 90, and
// (PES as it is) not at all to the negative side.
inline float Turn(float difference) {
  const float sign = 0.0f > difference ? -1.0f : 1.0f;
  const float size = difference > kTurnMost ? kTurnMost : 0.0f > difference ? 0.0f : difference;
  return size * sign;
}

}  // namespace pes::carrier_forward
