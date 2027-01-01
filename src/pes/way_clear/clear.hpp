// Whether the way from the noted target to a place is clear of the other side (PES's rules). No address of PES's here; angles in degrees.
#pragma once
#include <cmath>

namespace pes::way_clear {

struct Numbers {
  float on_the_target_squared = 2.25f;  // one standing this near it now closes the way outright
  float near_squared = 16;              // others count within this of it, now or when the ball gets there
  float sector_deg = 45;                // and within this of the way's bearing
};
inline constexpr Numbers kPes;

inline bool IsInTheSector(float way_deg, float to_him_deg, const Numbers& n = kPes) {
  float off = way_deg - to_him_deg;
  if (std::fabs(off) > 180.0f) off -= (0 <= off ? 1.0f : -1.0f) * 360.0f;
  return !(std::fabs(off) > n.sector_deg);
}

}  // namespace pes::way_clear
