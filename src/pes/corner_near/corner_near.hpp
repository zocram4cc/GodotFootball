// Where a man goes when the man he marks takes a corner. Rules only; pes_adapter.cpp answers from PES's match.
#pragma once

#include "numbers.hpp"

namespace pes::corner_near {

struct Spot {
  float x, z;
};

// Just up from the ball and wide on its flank; with a mate already there, farther up and farther in.
template <typename Him>
Spot PlaceAtTheCorner(Him& he, const Numbers& n) {
  const float way = he.Way(), flank = 0 > he.BallZ() ? -1.f : 1.f;
  const Spot near{way * n.near_up_m + he.BallX(), (he.LineUnknown1C() + n.near_beyond_m) * flank};
  if (!he.IsAMateThere(near.x, near.z, n.taken_within_m)) return near;
  const float x = way * n.other_up_m + he.BallX();
  const float side = 0 > he.BallZ() ? -1.f : 1.f;
  return {x, (he.HalfWidth() - n.other_inside_m) * side};
}

}  // namespace pes::corner_near
