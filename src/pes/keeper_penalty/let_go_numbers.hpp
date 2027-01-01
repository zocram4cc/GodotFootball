// Every number of "does the goalkeeper let the ball go" (0x140506BA0), as PES has them.
#pragma once

#include <cstdint>

namespace pes::keeper_penalty {

struct LetGoNumbers {
  float soon_s = 0.18f;              // s: called late with fewer frames than this, he judges from earlier on
  float first_look_s = 0.45f;        // s
  float horizon_s = 0.6f;            // s of the ball's flight he looks through
  float over_the_bar_by_s = 0.5f;    // s: one crossing over the bar later than this he does not leave
  float judges_from_s = 0.24f;       // s
  float on_the_ball_deg = 10.f;      // he faces the ball within this
  float way_out_seen_deg = 60.f;     // then the way out of his end may be this far off
  float back_turned_deg = 135.f;     // further off than this: his back is to it
  float half_turned_deg = 40.f;      // and between these two he does not judge
  float ball_side_deg = 90.f;        // the ball's side of him against the way out
  int refused_motion = 4;            // 0x140A75BE0 (OPEN its name): not with his front to it
  float fast_kmh = 50.f;             // km/h
  float margin_slow = 0.5f;          // m above the bar, a slow ball
  float margin_fast = 1.f;           // m, a fast one
  uint32_t never = 250;              // frame of the crossing before one is found
  float turn_rad = 6.2831855f;       // a full turn
  float deg_in_a_rad = 57.295776f;
  float comes_past_deg = 60.f;       // the ball passes him when it is this far off the side it is on now
  float close_m = 2.85f;             // m: it passes close
  float close_later_s = 0.37f;       // s; from then on
  float close_later_m = 3.3f;        // m counts as close
  float near_him_m = 2.5f;           // m: near enough that his ability decides
  float clear_of_him = 1.55f;        // m of sideways room for each unit of the scaled ability
  float over_the_bar_m = 0.2f;       // m above the bar
  float across_from_deg = 60.f;      // a flight this far off straight out of his end widens the round for opponents
  float across_full_deg = 90.f;
  float reach_m = 5.f;               // m: an opponent this near the ball still counts
  float reach_more_m = 5.f;          // and this much more for a flight across
  uint32_t third = 3;                // of a second: how long after the crossing nobody may be there
  float ball_radius = 0.10868593f;   // m
  float ball_across = 0.43474373f;   // m, twice two balls' radius
  float action_turn_deg = 60.f;
  float back_fast_kmh = 20.f;        // back turned: this fast inside the frame's size
  float back_running_kmh = 16.f;   // km/h: and he himself running faster than this (0x140477130)
  float back_near_m = 5.f;           // m along the goal line from where it crosses
  float post_band_out = 0.21737187f; // m, one ball
  float post_band_in = 1.0868593f;   // m inside the post
  float post_pace = 0.25f;           // of what he covers in the frames until then
  float post_side_m = 2.2f;          // m
  float post_off_line_m = 3.5f;      // m from the goal line
  float wide_band = 9.f;             // m outside the post
  float wide_of_him_squared = 6.25f; // m^2: 2.5 m from where he stands
  float scene_of_him_squared = 5.76f;  // m^2: 2.4 m
  int scene_leaves = 6;              // the scene's state (INF)
};

}  // namespace pes::keeper_penalty
