// The numbers of "does this man go for the ball" (0x1405B5A00).
#pragma once
#include <cstdint>

namespace pes::go_for_ball {

struct Numbers {
  float keeper_turned_deg = 120.0f, keeper_at_ball_m2 = 4.0f;
  int look_ticks = 250, look_step = 2;
  float paths_cross_margin = 2.0f;  // handed to 0x140A907C0
  float at_the_keeper_m2 = 9.0f, in_his_line_deg = 15.0f;
  float high_ball_m = 3.0f, bouncing_m = 0.5f, reach_low_ball = 8.0f, reach_bouncing_ball = 20.0f;  // of 0x14044E0D0
  float others_margin = 2.0f, facing_own_point_deg = 30.0f, off_the_ground_m = 1.0f;
  float much_nearer_m2 = 25.0f, near_enough_m2 = 60.0f, nearer_by_m = 4.0f, right_there_m = 5.0f;
};

inline constexpr Numbers kStock{};

}  // namespace pes::go_for_ball
