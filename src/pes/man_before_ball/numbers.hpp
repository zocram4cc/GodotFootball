// Who stands between a man and the ball (0x140A4FF30, asked by 0x140A539D0). Metres.
#pragma once

namespace pes::man_before_ball {

struct Numbers {
  float farther_squared = 4;  // m² beyond the ball's distance: the rest of the list is not looked at
  float short_of_ball = 0.2f; // he must stand at least this short of it
  float reaches_more = 0.1f;  // the ball at most so far above what 0x140A4EB80 answers for him
  int reach_of = 6;           // asked of 0x140A4EB80 (OPEN)
};
inline constexpr Numbers kPes{};

}  // namespace pes::man_before_ball
