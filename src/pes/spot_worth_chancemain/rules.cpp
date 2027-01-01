// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::spot_worth {

float Nearness(float distance_m) {
  float share = 1.0f;
  if (!(kNumbers.near_full_m >= distance_m))
    share = !(distance_m >= kNumbers.near_none_m) ? (distance_m - kNumbers.near_none_m) / -kNumbers.near_ramp_m : 0.0f;
  return share * kNumbers.each + 0.0f;
}

float Direction(float heading_deg, float wanted_deg) {
  float heading = heading_deg;
  if (heading < 0.0f) heading += 360.0f;
  else if (heading >= 360.0f) heading -= 360.0f;
  float off = heading - wanted_deg;
  if (std::fabs(off) > 180.0f) off -= (off < 0.0f ? -1.0f : 1.0f) * 360.0f;
  off = std::fabs(off);
  float share = 1.0f;
  if (!(kNumbers.off_full_deg >= off))
    share = !(off >= kNumbers.off_none_deg) ? (off - kNumbers.off_none_deg) / -kNumbers.off_ramp_deg : 0.0f;
  return share * kNumbers.each;
}

}  // namespace pes::spot_worth
