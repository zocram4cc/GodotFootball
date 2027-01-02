// What 0x140A4D350 holds fixed.
#pragma once

namespace pes::ball_to_point {

struct Numbers {
  int last_frame = 249;          // frames ahead: as far as the ball's course is asked
  float turned_away_deg = 160;   // the point is further off the ball's heading than this: it never gets there
  int coarse_frames = 5;         // halve until the two ends are closer than this, then step
};

inline constexpr Numbers kPes{};

}  // namespace pes::ball_to_point
