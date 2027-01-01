// The rules of 0x140973000, each named after what it tests. `urgency` is the caller's word (INF).
#pragma once

#include "numbers.hpp"

namespace pes::slide_loose_ball {

// 0 at none, 1 from 3 on.
inline float Share(int urgency) {
  const float value = float(urgency);
  if (0.f >= value) return 0.f;
  return value < kNumbers.urgency_full ? value / kNumbers.urgency_full : 1.f;
}
// For a slow ball the opponent may be this far by 0x140A4DD60's measure.
inline float MostForASlowBall(int urgency) { return Share(urgency) * kNumbers.slow_share + kNumbers.slow_base; }
// How unequal the two may be.
inline float MostUnequal(int urgency) { return float(urgency) * kNumbers.level_share + kNumbers.level_base; }

}  // namespace pes::slide_loose_ball
