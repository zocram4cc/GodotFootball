// The tick of the ball's forecast, between two, at which the ball is nearest a place on the ground. Not every tick is looked at: from the
// middle, halving the step, towards whichever of two neighbours is nearer.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::lanes {

// squared_at(tick): m2 over the ground from the ball at that tick to the place.
template <typename SquaredAt>
int32_t NearestTick(int32_t first, int32_t end, SquaredAt squared_at) {
  const int32_t count = end - first, last = end - 1;
  int32_t step = count / 2 + count % 2;
  int32_t tick = step + first < last ? step + first : last;
  while (step != 1) {
    const float here = squared_at(tick), next = squared_at(tick + 1);
    step = step / 2 + step % 2;
    if (here <= next || std::isunordered(here, next)) tick = tick - step > first ? tick - step : first;
    else tick = tick + step < last ? tick + step : last;
  }
  const float here = squared_at(tick), next = squared_at(tick + 1);
  if (!(here <= next || std::isunordered(here, next))) return tick + 1;
  if (tick > first && here > squared_at(tick - 1)) return tick - 1;
  return tick;
}

}  // namespace pes::lanes
