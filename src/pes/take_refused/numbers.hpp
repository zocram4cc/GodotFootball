// The numbers of "is this way of taking the ball out at that tick" (0x1405912D0); PES's values. Times are tenths of a second's ticks unless said.
#pragma once
#include <cstdint>

namespace pes::take_refused {

struct Numbers {
  uint32_t kind_56 = 56, kind_57 = 57, kind_58 = 58, kind_59 = 59;  // the asked kinds; OPEN: their names
  uint32_t dead_period = 9, dead_ball_state = 6;                    // OPEN
  uint32_t far_seconds = 3;
  float ground_m = 0.217371866106987f;  // the ball's radius
  // How far from him the ball may pass, by kind.
  float reach_56 = 6.0f, reach_57 = 5.0f, reach_other = 4.0f, reach_58 = 5.0f, reach_58_wide = 3.5f, wider_than_m = 2.0f;
  float full_height_cm = 180.0f;
  int height_asked = 6;  // which height 0x140A6D400 gives
  float volley_reach = 3.0f;
  float reach_57_far = 10.0f, reach_57_level_3 = 2.0f, reach_57_level_4 = 0.5f;
  float level_reach = 10.0f, level_reach_56 = 5.0f, level_1_reach = 4.0f, level_any_r15 = 3.5f, level_4_reach = 1.0f, level_3_reach = 3.0f;
  float high_56_m = 4.0f, high_m = 4.5f;
  float slow_kmh = 30.0f, medium_kmh = 45.0f, fast_kmh = 60.0f;
  float moving_over = 16.0f, low_m = 2.0f, head_high_m = 3.5f, near_m = 3.0f;
};

}  // namespace pes::take_refused
