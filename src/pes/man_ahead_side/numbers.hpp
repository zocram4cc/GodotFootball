// The numbers of 0x140618E40.
#pragma once

namespace pes::man_ahead_side {

struct Numbers {
  int order = 38, but_with_byte = 5;  // with this order only when the team's byte +0x288 + 64 * number is 5
  float most_from_middle_m = 2.0f;    // only from the middle of the pitch across
  float most_off_heading_deg = 90.0f;
  int same_side = 2, other_side = 0;
};

}  // namespace pes::man_ahead_side
