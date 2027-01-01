// The numbers of the spot past a side's line (0x1405A2F40); PES's values.
#pragma once

namespace pes::line_spot {

struct Numbers {
  float past_line_m = 5.0f;
  float short_of_goal_line_m = 3.0f;  // the spot stays this far inside
};

}  // namespace pes::line_spot
