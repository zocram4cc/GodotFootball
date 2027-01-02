// How much a place counts by how far up it is (0x142139410, asked by 0x142137F90). Metres.
#pragma once

namespace pes::forward_weight {

struct Numbers {
  float start_part = 3;      // the weight starts at the latest a third of the half length up
  float short_of_box = 5;    // and is full at the latest so far before the box line
};
inline constexpr Numbers kPes{};

}  // namespace pes::forward_weight
