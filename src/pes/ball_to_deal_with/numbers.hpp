#pragma once

namespace pes::ball_to_deal_with {

struct Numbers {
  float behind_deg = 90.f;        // the ball this far off his facing is behind him
  int no_touches = -1;            // of the count handed in: above this he has room for a touch
  float at_the_goal_deg = 6.f;    // the ball's side of the spot this near the way to the goal's side
  float bar_near_m = 0.1f;        // m from the goal line and above the bar: it hits the bar or misses
  float facing_off_deg = 65.f;    // his facing off the way to the ball
  float from_behind_deg = 125.f;
  float reach_factor = 1.8f;      // of the seconds handed in: how long the ball is followed
  float near_spot_squared = 1.10249984f;  // m^2: 1.05 m
  float far_round_deg = 130.f, right_round_deg = 170.f, straight_deg = 10.f;
  float fast_kmh = 33.f, rolling_kmh = 15.f;
  float towards_end_deg = 90.f;
  float reach_slack_s = 0.35f;
  float busy_s = 1.25f, free_s = 1.f;  // s an opponent needs to get there, below which he must act
};

}  // namespace pes::ball_to_deal_with
