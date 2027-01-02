// The numbers of the cost of one man going where another belongs. Values are PES's own, as the program holds them.
#pragma once

namespace pes::place_swap {

struct Numbers {
  float level_m = 1;        // handed to 0x140A4C720 with the two men's places up the pitch
  float own_lane_m = 10;    // metres across the pitch from his place in the formation
  float cost = 5;           // no unit
};

}  // namespace pes::place_swap
