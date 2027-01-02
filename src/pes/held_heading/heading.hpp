// Which way should he face (0x1409F2820)? Mostly towards the goal PES measures him from (its list of 0x140A71260, turned round), but
// forward when that is nearly forward already, and a right angle off forward when it is far from it.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::held_heading {

inline float InOneTurn(float deg, const Numbers& n) {
  if (0.0f > deg) return deg + n.turn_deg;
  if (deg >= n.turn_deg) return deg - n.turn_deg;
  return deg;
}

inline float Heading(float forward, float listed, const Numbers& n = {}) {
  const float opposite = InOneTurn(listed + n.half_turn_deg, n);
  float off = InOneTurn(opposite, n) - InOneTurn(forward, n);
  if (std::fabs(off) > n.half_turn_deg) off -= (0.0f <= off ? 1.0f : -1.0f) * n.turn_deg;
  // !(>) and >: a listed way that is not a number leaves him facing forward, as in PES.
  if (!(std::fabs(off) > n.take_listed_within_deg)) return std::fabs(off) > n.keep_forward_within_deg ? opposite : forward;
  const float side = 0.0f > off ? -1.0f : 1.0f;
  return forward + side * n.aside_deg;
}

}  // namespace pes::held_heading
