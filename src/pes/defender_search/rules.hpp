// The rules of the searches that need nothing of PES but numbers.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::defender_search {

// How many frames a tenth of a second is.
inline uint32_t FramesAhead(float fps) { return uint32_t(int64_t(fps * kPes.ahead_s + kPes.rounding)); }

inline bool SameSideOfTheMiddle(float a, float b) { return (0.0f <= a ? 1.0f : -1.0f) == (0.0f <= b ? 1.0f : -1.0f); }

// Further out from the middle of the pitch than `than`, on the same side.
inline bool IsWiderThan(float z, float than) { return std::fabs(z) > std::fabs(than) && SameSideOfTheMiddle(than, z); }

// A point wider than where the receiver is heading and wider than the ball is drawn in to the nearer of the two.
inline float DrawnIn(float z, float receiver, float ball) { return std::fabs(receiver - z) <= std::fabs(ball - z) ? receiver : ball; }

// How far the point is moved along its angle: by the kind asked for, else what the caller says.
inline float ShiftOfThePoint(int kind, float asked) {
  const float shift = asked > 0.0f ? asked : 0.0f;
  if (kind < 0) return shift;
  if (kind <= 1) return kPes.shift_by_kind_0_and_1_m;
  if (kind == 3 && kPes.tiny > shift) return kPes.shift_by_kind_3_m;
  return shift;
}

// An angle in degrees brought from (-360, 720) into [0, 360).
inline float WrappedOnce(float degrees) {
  if (degrees < 0.0f) return degrees + 360.0f;
  if (degrees >= 360.0f) return degrees + -360.0f;
  return degrees;
}

// The size of the turn between two directions, in degrees.
inline float Between(float difference) {
  if (std::fabs(difference) > 180.0f) difference -= (0.0f <= difference ? 1.0f : -1.0f) * 360.0f;
  return std::fabs(difference);
}

// How near a defender has to be to count, by the attack level of his team.
inline float CountsWithin(int attack_level) {
  const float level = float(attack_level);
  float part = 0.0f;
  if (kPes.radius_level_low < level) part = level < kPes.radius_level_high ? (level - kPes.radius_level_low) * kPes.radius_level_part : 1.0f;
  return part * kPes.radius_more_m + kPes.radius_m;
}

}  // namespace pes::defender_search
