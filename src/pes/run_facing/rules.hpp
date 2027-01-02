// The small sums of 0x140697050.
#pragma once

namespace pes::run_facing {

// 0 up to `from`, 1 from `to`, straight between
inline float Ramp(float v, float from, float to) {
  if (from >= v) return 0.0f;
  if (v >= to) return 1.0f;
  return (v - from) / (to - from);
}

// One turn added or taken, as PES does it
inline float Wrapped(float degrees, float full) {
  if (0.0f > degrees) return degrees + full;
  if (degrees >= full) return degrees - full;
  return degrees;
}

}  // namespace pes::run_facing
