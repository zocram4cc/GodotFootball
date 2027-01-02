// A point of a way from `from` to `to` that bows towards `control` (PES 0x14211C380): the nearer `at` projects onto the middle of the
// line and the smaller `roundness`, the more it is drawn off the end towards the control point.
#pragma once

#include <cmath>

#include "numbers.hpp"
#include "../windows_math.hpp"

namespace pes::bowed_point {

// The projected share kept between 0 and 2, as PES compares it.
inline float Kept(float t) {
  if (!(t <= kNumbers.share_most) && t == t) return kNumbers.share_most;
  return 0.f > t ? 0.f : t;
}

// A point beyond the end counts back: 1 - (r - 1).
inline float Mirrored(float r) { return r > 1.f ? 1.f - (r - 1.f) : r; }

// How far the end is drawn towards the control point.
inline float Draw(float share, float roundness) {
  const float s = roundness > 0.f ? roundness : 0.f;
  const float rest = std::fabs(1.f - share), inverse = 1.f / s;
  const float inner = 1.f - windows::powf(rest, inverse);
  return windows::powf(inner, s);
}

}  // namespace pes::bowed_point
