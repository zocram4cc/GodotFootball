// The numbers of where a line of a team stands (0x140687820), read from PES's program. Lengths in metres.
#pragma once
#include <cstdint>

namespace pes::line_depth {

struct Numbers {
  int32_t line_from_analysis = 2, line_of_the_depth_lines = 0;  // these two lines are read, not reckoned
  float share = 50.0f, share_of = 100.0f;                       // PES's blend of a value with itself
  float man_counts_within_m = 4.0f;                             // a man further off the expected line counts as this far off
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::line_depth
