// A direction in space made one metre long; no direction at all stays as it is.
#pragma once
#include <cmath>

namespace pes::lanes {

inline void MakeUnit(float* v) {
  const float x = v[0], y = v[1], z = v[2];
  const float length = std::sqrt(y * y + x * x + z * z);
  if (length == 0.0f) return;  // a length that is not a number divides all the same
  v[0] = x / length, v[1] = y / length, v[2] = z / length;
}

}  // namespace pes::lanes
