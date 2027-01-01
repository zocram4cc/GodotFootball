// Every number of 0x140582CB0.
#pragma once

namespace pes::ball_reaches_place {

struct Numbers {
  int striking_motion = 67;      // his motion's kind, PES's number
  int striking_action = 56;      // or his body's action
  float at_the_place = 0.0100000007f;    // squared metres: the ball is there
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::ball_reaches_place
