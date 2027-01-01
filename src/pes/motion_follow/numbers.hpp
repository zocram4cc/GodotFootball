// When a man in a motion may leave it, and which way he is turned then (0x140679470, asked by 0x140676F40). km/h, degrees, metres, percent.
#pragma once

namespace pes::motion_follow {

struct Numbers {
  int event_frames = 5;  // with 0x1448 at 2 (OPEN): so long after the ball's last event
  // How quick his pace makes it (0 to 1): all below `slow`, none from `calm_from` to `calm_to`, all from `fast`.
  float slow = 5, calm_from = 10, calm_to = 18, fast = 23;
  int part = 50;                                   // percent of the motion after which he may
  int action_own_rule = 0x33, action_never = 0x34;  // what his body does (INF)
  int action_part = 35;
  float turned_from = 100, turned_to = 135;        // between the motion's way and the ball's heading
  float mate_slow = 9, mate_fast = 14, mate_takes = -10;
  float wide_off = 87.5f;
  int wide_part = 80;
  float near_a = 2.5f, near_b = 2.5f, far_a = 7, far_b = 5;
  float near_takes = -0.2f;
  float away_from = 115, away_to = 135;
  float count_off = 80;
  float count_part = 75;
  float dir_same = 30, faces_it = 20;
};
inline constexpr Numbers kPes{};

}  // namespace pes::motion_follow
