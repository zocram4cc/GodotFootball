// Whether two different men are close enough for 0x1405B94F0 and 0x1405B98C0 to be asked about them (OPEN what they weigh): the distance
// between them, from the list kept for the first, may not be more than the range given plus 5 m.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::lanes {

inline bool InRange(float squared_m2, float range_m, const Numbers& n = kNumbers) {
  const float distance = std::sqrt(squared_m2), limit = range_m + n.range_margin_m;
  return distance <= limit || std::isunordered(distance, limit);
}

}  // namespace pes::lanes
