// Every number of the goalkeeper's preparation of his dive (PES's functions 0x14210AAD0 and 0x14210B890). Values are PES2021.exe's.
#pragma once

namespace pes::keeper_dive {

struct Numbers {
  // Times, as shares of a second.
  float after_an_event_s = 0.2f;      // he keeps off a new plan so long after the ball's last event touched the matter; also the rest of a jump
  float past_the_first_look_s = 3;    // a third of a second (a divisor): spare time on the first kind of reach
  float long_before_s = 0.4f;         // the second kind of reach is tried only when the ball is not further off than this beyond it
  float clip_frames_per_s = 48;       // what a time of a plan is counted in
  // The flight worked out by hand after an event that the prediction does not know yet.
  float gravity_mps2 = 9.8f;
  // Where a ball is "at the goal".
  float before_the_line_m = 0.3f;     // so near the goal line
  float over_the_bar_m = 0.3f;        // higher than the bar by this: it goes over
  float reach_spare_m = 0.1f;         // on top of his highest reach
  float past_the_box_m = 1;           // the ball is looked at only from so far past the box's line (towards the goal)
  float post_near_m = 1.2f;           // further inside the posts than this the whole ball must cross the line
  float over_the_line_m = 0.8f;       // nearer a post, or outside it, so much before the line counts
  // Angles, degrees.
  float well_off_goalward_deg = 80, right_behind_deg = 150, near_the_attack_deg = 45;
  float heads_off_deg = 30, dive_heading_off_deg = 30, ball_from_behind_deg = 90;
  // Distances.
  float under_him_squared_m2 = 0.7f * 0.7f;  // PES's last bit: a hair below 0.49f
  float too_far_squared_m2 = 1.3f * 1.3f;    // likewise, below 1.69f
  float keeps_the_spot_squared_m2 = 0.5f;
  // His height against the usual.
  float metres_per_cm = 0.01f, usual_height_m = 1.8f;
  // The save. The classes of dive reach so far for a keeper of 1.80 m; each counts `reach_share` per cent of the way to the next.
  float reach_a_m = 0.45f, reach_b_m = 0.9f, reach_c_m = 1.55f, reach_d_m = 2.05f, reach_e_m = 3.8f, reach_share = 85;
  float cm_in_a_metre = 100;
  float worth_moving_m = 2.5f;          // a ball nearer than this he does not move towards first
  float long_way_s = 2.8f;              // a ball that takes longer than this to cross gives him time
  float opponent_near_m = 8;            // an opponent so near the point
  float slow_clip = 5;                  // what 0x140477130 answers (OPEN)
  // A push of the ball that is asked about: metres an hour (16 km/h).
  float push_speed_mph = 16000, seconds_in_an_hour = 3600;
};

inline constexpr Numbers kPes{};

}  // namespace pes::keeper_dive
