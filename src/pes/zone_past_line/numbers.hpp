// The numbers of "which strip past the line shall he take" (0x1406966A0); PES's values.
#pragma once

namespace pes::zone_past_line {

struct Numbers {
  int strips = 33;             // across the pitch
  int least_rank = 35;         // a strip he rates lower is not looked at
  float from_him_at_most_m = 15.0f, from_aim_at_least_m = 5.0f;
  int opponents = 11;
  float in_the_way_m = 1.0f;   // handed to 0x140A907C0 with his way and an opponent
  float angle_full_deg = 45.0f, angle_score = 100.0f, other_side_from_m = 2.5f;
  float no_score = -10000.0f, no_distance = 10000.0f;
};

}  // namespace pes::zone_past_line
