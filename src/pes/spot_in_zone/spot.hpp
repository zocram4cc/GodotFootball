// PES's rules. Places are metres, up and across the pitch. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::spot_in_zone {

struct Zone {
  float up = 0, across = 0, long_up = 0, wide_across = 0;
};
// Moves `up` and `across` (the zone's middle) where the rules want them; false if that leaves the zone.
bool Fit(const Zone& zone, float direction, float his_up, float ball_across, float box_line, float goal_area, float& up, float& across,
         const Numbers& numbers = kPes);

}  // namespace pes::spot_in_zone
