// The numbers of "is the ball his to play" (0x1405A5C90).
#pragma once
#include <cstdint>

namespace pes::ball_to_play {

struct Numbers {
  float near_m2 = 42.25f;        // squared distance from the man to the ball
  float low_m = 1.2000000476837158f;
  float direction_off_deg = 90.0f;  // between the analysis's direction for him and the ball's heading
  float slow_kmh = 20.0f;
  float seconds_after_event = 0.20000000298023224f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::ball_to_play
