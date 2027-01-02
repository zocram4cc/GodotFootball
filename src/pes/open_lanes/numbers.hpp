// Every number of the table of open lanes up the pitch (PES's 0x142138220). Values are PES2021.exe's.
#pragma once

namespace pes::open_lanes {

struct Numbers {
  float behind_him_m = 1;                // a man covers from a metre behind where he stands
  float shadow_m = 100, shadow_1000 = 1000, shadow_0 = 0;  // handed to 0x140A53DF0 (INF: how far a man's shadow reaches)
  float shadow_side_deg = 50;            // the two edges of his shadow, either side of the way back
  float edge_m = 1000;                   // each edge so long
  float half_lanes_m = 35;               // lanes a metre apart, from -35 to 35
  float highest_lane = 70;
  float metre_parts = 100;
};

inline constexpr Numbers kPes{};

}  // namespace pes::open_lanes
