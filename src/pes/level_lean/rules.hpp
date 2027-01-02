// The ramp of 0x14063F230: +scale at 1 and below, 0 at 5.5, -scale at 10 and above.
#pragma once

namespace pes::level_lean {

inline constexpr float kMiddle = 5.5f, kLow = 1.0f, kHigh = 10.0f, kHalfSpan = 4.5f;

inline float Lean(float value, float scale) {
  if (!(value > kMiddle)) {
    if (kMiddle <= value) return 0.0f;
    float share = 1.0f;
    if (kLow < value) share = (value - kMiddle) / -kHalfSpan;
    return share * scale;
  }
  if (value < kHigh) return -((value - kMiddle) / kHalfSpan * scale);
  return -(1.0f * scale);
}

}  // namespace pes::level_lean
