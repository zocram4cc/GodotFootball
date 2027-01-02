// A level of a man's body in metres, by his height.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::body_heights {

inline bool ReachesAbove(uint32_t level) { return level == 6 || level == 7; }

// For every level but those two.
inline float Level(uint32_t level, float height_cm) {
  const float of_him = height_cm / kNumbers.measured_at_cm;
  if (level < 6) return of_him * kNumbers.level_m[level];
  return of_him * (level == 8 ? kNumbers.highest_m : kNumbers.other_m);
}

}  // namespace pes::body_heights
