// The numbers of 0x140633350 (metres and degrees). The motions are PES's own numbers.
#pragma once

#include <cstdint>

namespace pes::partner_way {

struct Numbers {
  int team = 11, mode_1 = 1, mode_2 = 2, mode_4 = 4, mode_6 = 6;  // INF the kind of the two men's move
  int state_13 = 13, state_14 = 14, anyone = 255;   // of 140A63950 (OPEN)
  float near_squared = 16.f;                        // 4 m of the point 0x14063FDC0 gives
  float line_margin = 6.f, beyond_line = 20.f, point_margin = 10.f;
  float mate_reach = 50.f, across_margin = 5.f;
  int busy_17 = 17, busy_20 = 20, busy_80 = 80, busy_82 = 82, busy_87 = 87;  // motions that take a mate out
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::partner_way
