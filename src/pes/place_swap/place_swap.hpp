// What it costs a man to go to a place in another's stead: nothing, or a fixed price. Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::place_swap {

// The price when the other is not far enough up (0x140A4C720), when the man's role number is below the other's, or when the place is more
// than 10 m across from his own in the formation.
template <typename Him>
float Cost(Him& he, const Numbers& n) {
  if (!he.IsTheOtherUpFrom(n.level_m)) return n.cost;
  const int mine = he.Role(), theirs = he.OthersRole();
  if (mine < theirs) return n.cost;
  if (he.AcrossFromHisPlace() > n.own_lane_m) return n.cost;
  return 0;
}

}  // namespace pes::place_swap
