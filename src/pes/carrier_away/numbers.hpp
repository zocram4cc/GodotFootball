// The numbers of "is the carrier getting away", to read and to tune. PES's own. Lengths are metres, angles degrees.
#pragma once

namespace pes::carrier_away {

struct Numbers {
  float slowest_mps = 0.6944444179534912f;  // under it a man has no course
  float along_our_way = 45;                 // degrees off our team's heading at most
  int level_above = 3;                      // of 0x140A58320 (INF: his speed level)
  float run_metres = 15000, seconds_per_hour = 3600;  // at least 15 km/h
  float behind_angle = 130, behind_length = 20;       // of 0x140A53DA0 (INF): nobody may be there
};

inline constexpr Numbers kPes{};

}  // namespace pes::carrier_away
