#include "rules.hpp"

#include <cmath>

namespace pes::mate_through {

float Cone(float across_m) {
  float share = 0.0f;
  if (!(kNumbers.cone_across_from_m >= across_m))
    share = !(across_m >= kNumbers.cone_across_full_m) ? (across_m - kNumbers.cone_across_from_m) / kNumbers.cone_across_ramp_m : 1.0f;
  share *= kNumbers.cone_wide_deg;
  share += kNumbers.cone_least_deg;
  return share;
}

float Folded(float deg) {
  if (std::fabs(deg) > 180.0f) deg -= (deg < 0.0f ? -1.0f : 1.0f) * 360.0f;
  return deg;
}

bool Great(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
  return a > kNumbers.great_rating || b > kNumbers.great_rating || ((unsigned(c) + d) & ~1u) > unsigned(kNumbers.great_pair);
}

}  // namespace pes::mate_through
