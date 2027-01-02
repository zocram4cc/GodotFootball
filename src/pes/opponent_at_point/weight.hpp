// 0x1405973B0: 0..1, how much an opponent stands at a point and deep with his line.
#pragma once

#include "numbers.hpp"

namespace pes::opponent_at_point {

// 1 up to `from`, 0 from `to`, between them in a line.
inline float Falls(float x, float from, float to) {
  if (!(from < x)) return 1.0f;
  return x < to ? (x - to) / (from - to) : 0.0f;
}

// `short_of_line`: m from his team's line towards his own goal side, as the asking team measures it.
inline float Weigh(const Numbers& n, float away, float short_of_line, float so_far) {
  const float near = Falls(away, n.on_it_m, n.clear_m);
  float weight = Falls(short_of_line, n.level_m, n.ahead_clear_m);
  weight = weight < near ? weight : near;
  return weight > so_far ? weight : so_far;
}

}  // namespace pes::opponent_at_point
