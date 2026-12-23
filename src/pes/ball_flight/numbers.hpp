// Small arithmetic of the ball's code. The order of the operations is PES's: another order is another last bit, and after 250 steps another track.
#pragma once
#include "pes_memory.hpp"

namespace pes::ball_flight {

inline constexpr float kPi = 3.14159274f;  // 0x142578480
inline constexpr float kKmhPerMps = 3.5999999f;  // 0x14259CE38

inline float MpsFromKmh(float kmh) { return kmh * 1000.0f / 3600.0f; }
inline float TurnsPerS(float radPerS) { return radPerS * 0.5f / kPi; }

// 0 up to `low`, 1 from `high` on, straight between them.
inline float Ramp(float x, float low, float high) {
  if (low >= x) return 0.0f;
  if (x >= high) return 1.0f;
  return (x - low) / (high - low);
}
// 1 up to `low`, 0 from `high` on, straight between them.
inline float Fade(float x, float low, float high) {
  if (low >= x) return 1.0f;
  if (x >= high) return 0.0f;
  return (x - high) / (low - high);
}
// `at_0` at t = 0, `at_1` at t = 1.
inline float Mix(float t, float at_0, float at_1) { return (1.0f - t) * at_0 + t * at_1; }

inline float Clamp(float x, float low, float high) { return x > high ? high : low > x ? low : x; }

}  // namespace pes::ball_flight
