// The two shares, each 0 to 1; the larger counts. Float operations are in PES's order.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::way_back {

// forward_x: his place along the side's way.
inline float Deep(float forward_x, float half_length) {
  const float full = kNumbers.deep_full_m - half_length, none = kNumbers.deep_none_m - half_length;
  if (full >= forward_x) return 1.0f;
  return forward_x >= none ? 0.0f : (forward_x - none) / (full - none);
}

inline float BehindHisPlace(float x, float place_x, float way) {
  if (!(place_x * way > x * way)) return 0.0f;
  const float behind = std::fabs(x - place_x);
  if (0.0f >= behind) return 0.0f;
  return behind >= kNumbers.behind_full_m ? 1.0f : behind * 0.125f;
}

}  // namespace pes::way_back
