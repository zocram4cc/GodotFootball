// A value of a man's place relative to the ball, raised over what 0x1405296B0 gives when 0x140A62180 counts any of the other side (OPEN
// both): most for a man a few metres inside to 30 m further in than a wide ball's side, near the ball.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// 0 outside (from, to), rising to 1 between from and full_from, falling from 1 between full_to and to.
inline float Outward(float out, const Numbers& n) {
  if (!(n.out_from_m < out || std::isunordered(n.out_from_m, out))) return 0.0f;
  if (!(out < n.out_to_m || std::isunordered(out, n.out_to_m))) return 0.0f;
  if (out < n.out_full_from_m || std::isunordered(out, n.out_full_from_m))
    return n.out_from_m < out || std::isunordered(n.out_from_m, out) ? (out - n.out_from_m) / (n.out_full_from_m - n.out_from_m) : 0.0f;
  if (!(n.out_full_to_m < out || std::isunordered(n.out_full_to_m, out))) return 1.0f;
  return out < n.out_to_m || std::isunordered(out, n.out_to_m) ? (out - n.out_to_m) / (n.out_full_to_m - n.out_to_m) : 0.0f;
}

inline float StretchedValue(float base, const float* man, const float* ball, const Numbers& n = kNumbers) {
  const float ball_z = ball[2];
  float out = man[2] - ball_z;
  const float dx = man[0] - ball[0];
  const float distance = std::sqrt(out * out + dx * dx);
  out *= 0.0f <= ball_z || std::isunordered(0.0f, ball_z) ? 1.0f : -1.0f;
  const float share_out = Outward(out, n);
  const float wide = std::fabs(ball_z);
  float share_wide = 0.0f;
  if (n.wide_from_m < wide || std::isunordered(n.wide_from_m, wide))
    share_wide = wide < n.wide_full_m || std::isunordered(wide, n.wide_full_m) ? (wide - n.wide_from_m) / (n.wide_full_m - n.wide_from_m)
                                                                               : 1.0f;
  float share_near = 1.0f;
  if (!(n.close_full_m >= distance))
    share_near = distance < n.close_none_m || std::isunordered(distance, n.close_none_m)
                     ? (distance - n.close_none_m) / (n.close_full_m - n.close_none_m)
                     : 0.0f;
  float value = share_wide * share_out;
  value *= share_near;
  return value <= base || std::isunordered(value, base) ? base : value;
}

}  // namespace pes::lanes
