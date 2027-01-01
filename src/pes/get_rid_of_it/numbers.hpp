#pragma once

#include <cstdint>

namespace pes::get_rid_of_it {

struct Numbers {
  int always_build_up = 6;          // of the team's record +0x6D4: at this value the answer is always yes (OPEN what it is)
  int free_scene_kinds[4] = {1, 2, 3, 16};  // in these scenes, his side's, an untouched ball is left (OPEN)
  float down_within_m = 1.5f;       // an opponent farther than this in one more state (0x140A6E580) does not count
  float at_his_back_within_m = 2.f;  // nearer than this he only counts from in front
  float at_his_back_deg = 135.f;
  float facing_deg = 90.f;          // an opponent facing, or running, this near the way to the ball presses
  float running_kmh = 5.f;
  float moving_mps = 0.69444442f;   // m/s: from which a run has a direction
  float goal_near_squared = 900.f;  // m^2: within 30 m of his own goal
  float box_squared = 400.f;        // m^2: 20 m
  float line_slack_m = 30.f;        // what 0x140A4C720 is asked with
  float free_way_deg = 160.f, free_way_m = 100.f;  // what 0x140A4FEA0 is asked about
  int crowd = 2;                    // more pressing men than this and nobody free: yes
  float forward_limit_m = 5.f;      // far from his goal: only with the ball short of this less the field's +0x18
  float chest = 0.9f;               // of his height: an opponent close and the ball above this
  float ball_low_m = 0.5f;
  float corner_squared = 225.f, corner_close_squared = 100.f;  // m^2: 15 and 10 m from a corner flag
  float over_head_m = 0.1f;         // m above his height
  float danger = 25.f;              // 0x140A71480 below this: yes (OPEN what it measures)
  uint32_t looks_ahead = 30;        // frames of the ball's flight looked at for the goal mouth
};

}  // namespace pes::get_rid_of_it
