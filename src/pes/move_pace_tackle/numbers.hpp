// The numbers of 0x1405B9200, as PES has them. "Pace" (1 to 4) is handed to 0x140A85A70, "gait" (2 or 3) is kept at +4 of the move's record;
// INF: both names, from how they follow the distance.
#pragma once

namespace pes::move_pace {

struct Numbers {
  int usual = 3, slowest = 1, slow = 2, fastest = 4;
  int gait_running = 2, gait_steady = 3;
  float there_m2 = 2.25f, near_m2 = 9.0f, closing_m2 = 49.0f;  // 1.5 m, 3 m, 7 m
  float at_once_m2 = 1.0f;
  float time_left = 11.0f;  // OPEN: what 0x14042D470 answers for a distance
  float same_way_deg = 30.0f;
};
inline constexpr Numbers kPes{};

}  // namespace pes::move_pace
