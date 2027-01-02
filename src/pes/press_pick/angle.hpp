// The small sums of "which man is sent to press too".
#pragma once
#include <cmath>

namespace pes::press_pick {

// How far apart two bearings are, 0 to 180.
inline float Apart(float a, float b) {
  float off = a - b;
  if (!(std::abs(off) <= 180.0f)) off -= (0 <= off ? 1.0f : -1.0f) * 360.0f;
  return std::abs(off);
}

}  // namespace pes::press_pick
