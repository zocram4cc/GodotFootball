// The numbers of 0x140639100.
#pragma once

namespace pes::ball_point {

struct Numbers {
  float near_m = 4.0f, far_m = 8.0f;      // the man's distance to the ball
  float per_m = 0.25f;                    // 1 / (far - near)
  float lead_least_s = 0.3f;              // how far ahead of the ball the point lies, for a near man
  float lead_more_s = 0.3f;               // added by a far one
  float lead_kind_s = 0.2f;               // added when 0x140A75BE0 answers 4 of the man on the ball
  float kick_struck_share = 0.4f;         // of the frames to contact: past this the kick's own bearing counts
  float free_look_s = 0.1f;               // a free ball is looked at this far ahead
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::ball_point
