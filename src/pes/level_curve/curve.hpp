// What a curve is worth at a level (0x140A603C0): the value of the level's whole step, and for a smooth curve part of the way to the next.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::level_curve {

// One curve as PES holds it.
struct Curve {
  uint8_t smooth;
  uint8_t padding[3];
  float at_step[7];
};

inline float At(const Curve* curves, int curve, int level, const Numbers& n = {}) {
  if (uint32_t(curve) >= uint32_t(n.curves)) return 0.0f;
  int step = level / n.level_per_step;
  const int over = level - step * n.level_per_step;
  if (step > n.last_step) step = n.last_step;
  if (step < 0) step = 0;
  const Curve& c = curves[curve];
  if (step == 0 || step == n.last_step || c.smooth == 0 || over == 0) return c.at_step[step];
  const float full = float(n.level_per_step), left = float(over);
  float share = 0.0f;
  if (0.0f < left) share = left < full ? left / full : 1.0f;
  return (c.at_step[step + 1] - c.at_step[step]) * (share * full) / full + c.at_step[step];
}

}  // namespace pes::level_curve
