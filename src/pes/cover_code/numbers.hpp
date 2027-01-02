// The numbers of 0x14062D350, in PES's own values.
#pragma once

namespace pes::cover_code {

struct Numbers {
  float last_man_level_m = 2.0f;                               // the next man of his code no further past the ball than this
  float line_margin_m = 5.0f, line_margin_without_flag_m = 2.0f;  // handed to 0x140A4C720 (the second comes on top)
  float forward_part_below = 3.0f;                             // of the description's figure at +4
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::cover_code
