// The numbers of "which man is sent to press too", to read and to tune. PES's own. Lengths are metres, angles degrees, times seconds.
// INF: what the number is for is read from how it is used, not known.
#pragma once
#include <cstdint>

namespace pes::press_pick {

struct Numbers {
  // How far from the man a mate may be.
  float reach = 10, reach_ordered = 22, reach_instructed = 15, reach_chasing = 13;
  float reach_more_for_the_preferred = 3;
  float reach_low = 6, reach_high = 12;   // the later, lower cap: by the team's attack level and plan
  int high_level = 3;
  float runs_at_him_kmh = 5;              // the man faster than this and ...
  float running_at_degrees = 60;          // ... within this of the mate
  float running_short_reach = 10;         // then a reach shorter than this gets as much again (PES's own numbers give none)
  float chase_seconds = 5;                // a chase older than this takes anybody

  float line_degrees = 50, line_degrees_preferred = 40;  // mode 7: off the third man, seen from the man
  float side_degrees = 100;                              // mode 4: the same
  float ahead_of_spot = 10, ahead_of_spot_preferred = 5;  // m: mode 4, no further up than this beyond his place
  float pass_near = 30.25f;                              // of 0x1404C8EA0 (INF: metres squared from the pass)
  int late_play_seconds = 4;                             // of 0x140A74EC0
};

inline constexpr Numbers kPes{};

}  // namespace pes::press_pick
