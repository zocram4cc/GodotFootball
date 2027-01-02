// For a man whose entry in a table of his side says 3 or 4 (OPEN what these are): whether a mate marked the same way is within 18 m of the
// ball and not more than 4 m ahead of him. For every other man the answer is simply yes.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES: kind_of(place in the side), direction() (+1 or -1 along x), side(), playing(index), position(man), ball() (m).
template <typename W>
bool FreeOrMateNearBall(W& w, uint32_t man, const Numbers& n = kNumbers) {
  const uint32_t place = man <= n.last_man ? man % n.side_size : 0;
  if (w.kind_of(place) - n.first_marked_kind > 1u) return true;
  const int8_t direction = w.direction();
  const float* mine = w.position(man);
  for (uint32_t k = 0; k < n.side_size; ++k) {
    const uint32_t mate = w.side() * n.side_size + k;
    if (mate > n.last_man || !w.playing(mate) || mate == man) continue;
    if (w.kind_of(k) - n.first_marked_kind > 1u) continue;
    const float* his = w.position(mate);
    const float sign = float(direction);
    if (!(his[0] * sign <= mine[0] * sign || std::isunordered(his[0] * sign, mine[0] * sign)) && std::fabs(mine[0] - his[0]) > n.most_ahead_m)
      continue;
    const float dz = his[2] - w.ball()[2], dx = his[0] - w.ball()[0];
    const float squared = dz * dz + dx * dx;
    if (squared <= n.mate_from_ball_m2 || std::isunordered(squared, n.mate_from_ball_m2)) return true;
  }
  return false;
}

}  // namespace pes::lanes
