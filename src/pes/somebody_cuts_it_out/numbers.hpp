// Every number of "somebody else gets to that ball first" (PES's 0x140A53690). Values are PES2021.exe's.
#pragma once
#include <cstdint>

namespace pes::somebody_cuts_it_out {

struct Numbers {
  uint32_t first_tick = 2, tick_span = 247;  // asked only for a ball 2 to 249 ticks off
  int jump_of_the_man = 5, jump_of_the_other = 6;  // the two reaches of 0x140A4EB80 (OPEN)
  float farther_squared_m2 = 4;              // no one whose listed distance is beyond the ball's by this
  float over_reach_m = 0.1f;
};

inline constexpr Numbers kPes{};

}  // namespace pes::somebody_cuts_it_out
