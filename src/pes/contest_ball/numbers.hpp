// The numbers of "may he contest the ball with this man" (0x14096FDA0), each PES's own. Degrees and metres unless named.
#pragma once

namespace pes::contest_ball {

struct Numbers {
  float carried_on_s = 0.05f;       // both are carried on by their movement this long
  float opp_side_deg = 112.5f;      // between where he faces and the other man
  float opp_ball_m = 2.0f;
  float behind_him_deg = 135.0f;
  float beside_m = 0.8f, facing_ball_deg = 90.0f, slow_ball = 5.0f;  // the last as 0x14042D470 gives a speed
  float way_blocked_m = 1.0f;
  float from_behind_deg = 135.0f;
  float angle_plain = 45.0f, angle_one = 11.25f, angle_two = 0.0f;  // by his level 0, 1, 2
  float turned_deg = 25.0f;
  float turn_share = 0.75f, reach_deg = 60.0f, reach_m = 10.0f;
  float line_near_m = 10.0f;
  float near_m = 1.0f, far_m = 1.5f;
  float margin_0 = 0.075f, margin_1 = 0.1f, margin_2 = 0.125f;  // of 0x141E532E0
  float rank_reach = 100.0f;        // teammates past this measure are not looked at
  float nearer_mate = 1.5f;
  float aim_deg = 90.0f, aim_running_deg = 65.0f, running_kmh = 8.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::contest_ball
