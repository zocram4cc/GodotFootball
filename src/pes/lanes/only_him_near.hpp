// Whether one named opponent of a man (0x140A62960 names him, OPEN what he is) is the nearest of his side to a place, with no other of them
// within 5 m of it.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES: named_opponent(side) (of the side given), list_of(side), playing(index), position(man) (m).
template <typename W>
bool OnlyHimNear(W& w, int32_t man, const float* place, uint8_t level, const Numbers& n = kNumbers) {
  if (level >= n.least_level) return false;
  const int32_t side = man >= 11 && man < 22 ? 1 : 0;
  const uint32_t him = w.named_opponent(side == 0 ? 1 : 0);
  if (him > n.last_man) return false;
  const int32_t list = w.list_of(side);
  float least = n.furthest_m2;
  uint32_t nearest = n.nobody;
  for (int32_t k = 0; k < int32_t(n.side_size); ++k) {
    const uint32_t other = uint32_t(list * 11 + k);
    if (other > n.last_man || !w.playing(other)) continue;
    const float* position = w.position(other);
    const float dz = position[2] - place[2], dx = position[0] - place[0];
    const float squared = dz * dz + dx * dx;
    if (him != other && n.others_clear_m2 > squared) return false;
    if (least > squared) least = squared, nearest = other;
  }
  return nearest == him;
}

}  // namespace pes::lanes
