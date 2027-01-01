// The numbers of whether a man may be picked for a run off the ball. Values are PES's own, as the program holds them.
#pragma once

namespace pes::may_be_picked {

struct Numbers {
  float near_across_m = 20;            // no farther from the ball across the pitch, and ...
  float far_squared = 1024;            // ... no more than 32 m from it in all, squared
  float inside_goal_area_m = 2, across_from_ball_m = 3, ball_margin_m = 1.2f;  // a ball wide and far up ...
  float wide_ball_turn_deg = 70;       // ... his way has to be turned this far from the attack, at least
  float flank_m = -8, ahead_of_ball_m = 12;
  float sector_deg = 90, sector_m = 20;
  float runs_off_deg = 65;
  float fast = 17;                     // handed to 0x1404C8DC0 (a speed in PES's unit of it)
  float slowest_mps = 0.6944444179534912f;  // 2.5 km/h, PES's last bit (2.5f / 3.6f is one step above it)
  int word_7 = 7;
  float wide_of_box_m = 4.5f, inside_for_word_m = 1.5f, past_box_m = 1.5f, short_of_box_m = 19.5f;
};

}  // namespace pes::may_be_picked
