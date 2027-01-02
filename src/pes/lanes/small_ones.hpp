// Small things the questions above lean on.
#pragma once
#include <cstdint>

namespace pes::lanes {

// A pair of values mirrored: each takes the other's, sign turned.
inline void SwapAndNegate(float* pair) {
  const float first = pair[0], second = pair[1];
  pair[0] = -second;
  pair[1] = -first;
}

// A record that starts as kind 3 (OPEN) with nothing else in it.
inline void Clear(uint32_t* record) {
  record[0] = 3;
  for (int k = 1; k < 7; ++k) record[k] = 0;
}

// Whole ticks of some seconds; 1 for what would come out below 0.
inline int32_t WholeTicks(float ticks) {
  const int32_t whole = ticks >= -2147483648.0f && ticks < 2147483648.0f ? int32_t(ticks) : INT32_MIN;
  return whole < 0 ? 1 : whole;
}

}  // namespace pes::lanes
