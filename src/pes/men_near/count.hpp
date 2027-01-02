// How many men of a side will be within so many metres of a spot, so many frames from now (0x140A4F720).
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::men_near {

inline constexpr uint32_t kTeam = 11, kEveryone = 22;

struct Flat {
  float x, z;
};

// `left_out`: a bit for each man of the side, by his number in the team. `He` says where a man will be.
template <class He>
uint8_t Count(He& he, const Numbers& n, Flat spot, uint32_t side, float metres, uint8_t frames, uint16_t left_out) {
  if (side == 2) return 0;
  uint8_t count = 0;
  for (uint32_t i = 0; i < kTeam; ++i) {
    const uint32_t man = side * kTeam + i;
    if (man >= kEveryone || (left_out >> i) & 1) continue;
    const Flat then = he.Ahead(man, frames, n.moving_mps);
    const float dz = spot.z - then.z, dx = spot.x - then.x;
    if (!(dz * dz + dx * dx >= metres * metres)) ++count;
  }
  return count;
}

}  // namespace pes::men_near
