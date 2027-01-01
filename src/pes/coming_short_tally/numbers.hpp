// The numbers of 0x140923E90. Motions and the side's setting are PES's own numbers.
#pragma once

#include <cstdint>

namespace pes::coming_short_tally {

struct Numbers {
  int match_state = 3;                  // match +0x116C
  int side_setting_out = 4, side_setting_first = 0, side_setting_second = 2;  // side +0xB6E4 (OPEN)
  int motion_a = 45, motion_b = 47;     // motions of a man coming for the ball (INF)
  int team = 11;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::coming_short_tally
