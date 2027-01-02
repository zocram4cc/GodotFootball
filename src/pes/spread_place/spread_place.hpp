// The place for one of a row: a named table gives a width and a depth; place number `which` of twenty across that width, centred.
#pragma once

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::spread_place {

inline carrier::Vec3 PlaceInTheRow(const Numbers& n, const float* table, int which) {
  return {table[0] / n.parts * float(which) - table[0] * n.half, 0.f, table[1] + n.further};
}

}  // namespace pes::spread_place
