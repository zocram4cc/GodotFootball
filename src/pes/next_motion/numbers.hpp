// Which motion a man goes into (0x1409F2450, asked by 0x1409F4580). PES's motion ids; their names are INF.
#pragma once

namespace pes::next_motion {

struct Numbers {
  int none = 0, plain = 2, turning = 3, other = 4, kept = 6;
};
inline constexpr Numbers kPes{};

}  // namespace pes::next_motion
