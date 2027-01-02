// Every number of PES's 0x1405AA6B0, whether a man is free to break forward. Values are PES2021.exe's. The flag and the table's grade are OPEN.
#pragma once
#include <cstdint>

namespace pes::free_to_break {

struct Numbers {
  int flag_above = 3;                // a number PES keeps for him (team +0x4C00): above this
  uint8_t grade_most = 2;            // his grade in the analysis (0x140A714E0, +0xB2)
  float short_of_line_m = 8;         // he is no further up than this short of the box's line
  float target_behind_m = -10;       // 0x140A4C720's slack: the ball is not meant for a place beyond him
  float target_of_theirs_m = 10;     // ... the place is by this near their number of the analysis
  float receiver_m = 6;              // and he is not so far ahead of the receiver
};

inline constexpr Numbers kPes{};

}  // namespace pes::free_to_break
