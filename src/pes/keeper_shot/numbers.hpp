// The numbers of "is this shot in doubt" (0x140508600); PES's values.
#pragma once
#include <cstdint>

namespace pes::keeper_shot {

struct Numbers {
  float short_of_box_m = 5.0f;    // a shot aimed this far short of the box line still counts
  float low_ball_m = 0.5f;        // under this height a ball somebody has is on the ground
  float too_high_m = 3.0f;        // a ball this high at the asked tick is no doubt
  float tracked_ticks = 250.0f;   // how far the ball is predicted; the last is one less
  uint32_t last_tick = 249;
  float stretch_cm_per_s = 2.2f;  // what his distance to the point gains over the first second, times 100 and back
  float turned_deg = 180.0f;
  int sides = 2, men_per_side = 11, looked_at_per_side = 6;
  int first_men = 3;              // of a side's six, those who count whatever they do
  int running_action = 5;         // a man's action; OPEN: its name
  uint32_t soon_tick_rates = 4;   // a man is soon within the asked tick plus this many seconds of ticks
  float soon_s = 3.5f;            // a man later than this counts only if he runs
  float shot_cone_deg = 120.0f, shot_cone_reach_m = 0.8f;
  float ahead_s = 0.2f, ahead_round = 0.5f;  // where a man is seen a moment on: ticks, rounded
  float ball_cone_deg = 2.0f, ball_cone_short_m = 0.5f;  // OPEN: 2.0 may be a half width
  float reach_wide_m = 1.2f, heading_wide_m = 1.5f;      // OPEN: as above, for the two looks past me
  float before_him_deg = 90.0f;   // a point this far off where I look is not looked at
  float same_line_deg = 30.0f;
  int skill_from = 3;             // what 0x140A75BE0 answers; OPEN: its name
  int motion_21 = 21;             // a clip's motion that may not count; OPEN: its name
  float head_over_m = 0.108685933f;  // added to the height a man reaches
  int reach_asked = 7;            // which height 0x140A4EB80 is asked for
};

}  // namespace pes::keeper_shot
