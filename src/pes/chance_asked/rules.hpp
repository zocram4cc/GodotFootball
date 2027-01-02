// The rules of these questions that need nothing but numbers. Float operations are in PES's order.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::chance_asked {

// 0 up to `free`, 1 from `full`, even in between.
inline float ShareAbove(float value, float free, float full) {
  if (free >= value) return 0.0f;  // an unordered number passes both tests, as in PES
  return value >= full ? 1.0f : (value - free) / (full - free);
}

// Into 0 to 360, one turn at most.
inline float WrapDegrees(float angle) {
  if (!(0.0f <= angle)) return angle + 360.0f;
  return angle < 360.0f ? angle : angle + -360.0f;
}

// What the one-at-a-time run is worth: less the more 0x1405988F0 says of the place (up to 10), the further he and the place are across from the ball
// and from each other (up to 5 each).
inline float SingledWorth(float pressure, float man_across, float place_across, float ball_across) {
  const Numbers& n = kNumbers;
  float share;
  if (!(n.pressure_free >= pressure))
    share = pressure >= n.pressure_full ? 0.0f : (pressure - n.pressure_full) / -(n.pressure_full - n.pressure_free);
  else
    share = 1.0f;
  float worth = n.worth_full - share * n.pressure_cost;
  worth -= ShareAbove(std::fabs(man_across - ball_across), n.across_free_m, n.across_full_m) * n.across_cost;
  worth -= ShareAbove(std::fabs(place_across - ball_across), n.across_free_m, n.across_full_m) * n.across_cost;
  worth -= ShareAbove(std::fabs(place_across - man_across), n.run_across_free_m, n.run_across_full_m) * n.across_cost;
  return worth;
}

}  // namespace pes::chance_asked
