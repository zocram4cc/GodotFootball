// Every number of where a man stands at a restart (0x1409F5840). Metres and degrees.
#pragma once

namespace pes::restart_stand {

struct Numbers {
  float bench_x = -25.0f, bench_step_m = 3.0f, bench_start_m = 10.0f;  // phase 0x17
  float step_back_m = 1.5f;
  float kick_side_x = -0.25f, kick_side_z = 0.45f, foot_x = 0.55f, foot_z = 0.25f;  // times the fifth argument
  float second_x = 0.1f, second_z = -1.5f, second_other_x = -0.5f;
  float turned_deg = 270.0f, first_way_m = 1.0f, short_way_m = 0.4f, sideways_deg = 90.0f;
  float pair_step_m = 0.5f;               // a man of the wall from the next
  float goal_near_m = 2.0f, line_keeper_m = 0.5f;
  float far_spot_m = 20.0f, near_goal_m = 20.0f;
  float wall_in_m = 0.3f, reach_near_m = 1.5f, reach_m = 1.0f, short_of_ball_m = 0.5f, off_line_m = 0.3f;
  float close_goal_m = 36.0f;
  float third_x = -12.0f, fourth_x = 10.0f, fourth_z = 15.0f;
  float clamp_m = 5.0f;                   // beyond the pitch's half sizes
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::restart_stand
