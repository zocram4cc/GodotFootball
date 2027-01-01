// The numbers of 0x1406177B0, in PES's own values.
#pragma once

namespace pes::goes_near_ball {

struct Numbers {
  float near_ball_m2 = 225.0f;  // squared, over the pitch: further from the ball than this, no

  // A man already well forward who is running.
  float running_margin = 32.7f, running_m = 100.0f;  // running: faster than 100 / (32.7 * logic frames a second), PES's speed figure
  float turned_deg = 95.0f;                          // running further off the team's heading than this is enough for a yes

  // Otherwise others of the side's list must be inside the pitch's width figure.
  float beyond_width_m = 2.0f;
  int others_needed = 2;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::goes_near_ball
