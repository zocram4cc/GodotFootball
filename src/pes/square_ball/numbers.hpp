// May the ball be played square past an opponent to a spot (0x1405A65A0). Metres, seconds, degrees.
#pragma once

namespace pes::square_ball {

struct Numbers {
  int asked_below = 100;         // the fourth argument: from this on the answer is no (OPEN)
  float pass_off_way = 40;       // the pass turned at least so far off the team's way
  float their_seconds = 0.4f;    // the nearest of theirs runs on so long
  float their_clear_squared = 2.25f;  // m², and is not then this near the spot
  float his_off_way = 32;        // the way from the ball to him, at least so far off the team's way
};
inline constexpr Numbers kPes{};

}  // namespace pes::square_ball
