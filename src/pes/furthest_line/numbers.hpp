// 0x140599E90 has no numbers of its own: it takes the furthest of a line, the ball and two opponents.
#pragma once

namespace pes::furthest_line {

struct Numbers {
  int players = 22;  // an id below this is a man
};
inline constexpr Numbers kPes{};

}  // namespace pes::furthest_line
