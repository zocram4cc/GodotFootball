// The spot in a zone of the box a man makes for at a cross (0x140619F30). Metres.
#pragma once

namespace pes::spot_in_zone {

struct Numbers {
  float beyond_box_line = 1;  // metres short of the box line: not farther out than this
  float past_him = 5;         // and this far behind where he is already
  float near_post_side = 2;   // m less across on the ball's side of the goal area
};
inline constexpr Numbers kPes{};

}  // namespace pes::spot_in_zone
