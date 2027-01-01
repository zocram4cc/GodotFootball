// The numbers of 0x140A6BA90. The two limits of the time left are read from the program (0x142647C64, 0x142647C68).
#pragma once

#include <cstdint>

namespace pes::clock_allowance {

struct Numbers {
  float clock_below = 21600.f;  // match +0x1170 (INF the match clock)
  int held_19 = 19;             // match +0x11B0 (OPEN)
  uint16_t nothing = 0, one = 1, three = 3, five = 5;
  // per period of match +0x1168 (1, 3, 5, 7): by how much the amount is counted
  uint16_t first_half = 20, second_half = 35, extra_halves = 20;
  uint32_t divided_by = 60;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::clock_allowance
