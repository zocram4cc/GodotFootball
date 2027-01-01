#pragma once

#include "numbers.hpp"

namespace pes::dribble_ways {

// an angle in degrees, brought one turn back into [0, 360)
inline float OneTurnOf(const Numbers& n, float angle) {
  if (0.f > angle) return angle + n.full_circle;
  if (!(angle < n.full_circle)) return angle + -n.full_circle;
  return angle;
}

}  // namespace pes::dribble_ways
