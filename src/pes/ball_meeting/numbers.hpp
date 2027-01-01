// The numbers of the man's meeting with the ball at a tick (0x140581D40).
#pragma once
#include <cstdint>

namespace pes::ball_meeting {

struct Numbers {
  float slow_ball_kmh = 75.0f;       // under it the first look is taken
  float soon_seconds = 0.5f;
  int touch_kind_asked = 56;         // handed to 0x1406B4580
  int long_kick_kind = 15;
  float by_their_line_m = 3.0f, beside_goal_m = 1.0f;  // against the field's +0x00 and +0x08
  float facing_off_ball_deg = 90.0f, facing_off_path_deg = 75.0f;
  float fast_ball_of_4C8DC0 = 16.0f;
  float stays_apart_m2 = 16.0f;
  float high_ball_m = 1.0f, facing_ball_deg = 15.0f, at_target_m2 = 1.2100000381469727f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::ball_meeting
