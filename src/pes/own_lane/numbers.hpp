// A man told to keep his lane (instruction 10, name INF) goes only for spots near it (0x140596470). Metres.
#pragma once

namespace pes::own_lane {

struct Numbers {
  int told = 10;      // the instruction
  float lane = 10;    // metres across from his place in the shape
};
inline constexpr Numbers kPes{};

}  // namespace pes::own_lane
