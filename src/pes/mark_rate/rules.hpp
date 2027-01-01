// The ramps of the marking rate.
#pragma once

namespace pes::mark_rate {

// 0 up to -2 m, rising to 1 at 0, 1 up to `flat`, falling by `slope` a metre to 0 at `end`: how far beyond the line he is.
inline float BeyondLine(float by, float flat, float end, float slope) {
  if (!(-2.0f < by)) return 0.0f;
  if (!(by < end)) return 0.0f;
  if (!(by < 0.0f) && !(flat < by)) return 1.0f;
  if (!(0.0f <= by)) return (by - -2.0f) * 0.5f;
  if (!(flat < by)) return 1.0f;
  return (by - end) * -slope;
}

// 1 up to `near`, falling to 0 at `far`.
inline float Fading(float value, float near, float far) {
  if (!(near < value)) return 1.0f;
  if (value < far) return (value - far) / -(far - near);
  return 0.0f;
}

// 0 up to `low`, rising to 1 at `high`.
inline float Rising(float value, float low, float high) {
  if (!(low < value)) return 0.0f;
  if (value < high) return (value - low) / (high - low);
  return 1.0f;
}

}  // namespace pes::mark_rate
