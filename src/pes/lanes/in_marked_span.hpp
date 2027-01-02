// In one phase of play (the match's word at +0x1554 is 5, OPEN what): whether a man, not beyond a line of his side, stands across the pitch
// within the span of the places marked in his side's record, widened by a margin. Two places at least have to be marked.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES: side_blocked() (the side's record and one question of the teams), direction(), position(man), line_x() (m), marked()
// (bits of places in the side), playing(index), place_z(k) (m).
template <typename W>
bool InMarkedSpan(W& w, uint32_t man, uint32_t side, bool narrow, const Numbers& n = kNumbers) {
  if (w.blocked()) return false;
  const int8_t direction = w.direction();
  const float* position = w.position(man);
  if (float(direction) * position[0] > (narrow ? n.beyond_narrow_m : n.beyond_wide_m) + w.line_x()) return false;
  const uint32_t marked = w.marked();
  float least = n.span_start_m, most = -n.span_start_m;
  uint8_t count = 0;
  for (uint32_t k = 0; k < n.side_size; ++k) {
    const uint32_t index = side * n.side_size + k;
    if (index > n.last_man || !w.playing(index) || !((marked >> k) & 1)) continue;
    const float z = w.place_z(k);
    ++count;
    most = z > most ? z : most;
    least = z < least ? z : least;
  }
  if (count <= 1) return false;
  const float margin = narrow ? n.margin_narrow_m : n.margin_wide_m;
  if (position[2] > margin + most) return false;
  return !(least - margin > position[2]);
}

}  // namespace pes::lanes
