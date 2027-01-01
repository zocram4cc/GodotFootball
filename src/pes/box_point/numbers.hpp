// What 0x1406192D0 holds fixed: which of the places offered in the area a man should go to, for a ball that comes from a point.
#pragma once

namespace pes::box_point {

struct Numbers {
  float box_margin_m = 2.0f;          // a place may be this far outside the area's line (field +0x18)
  float side_margin_m = 2.5f;         // and this far outside its sides (field +0x14)
  float from_ball_across_m = 5.0f;    // across the pitch at least this far from where the ball comes from
  float reach_squared = 324.0f;       // m²: at most 18 m from him
  float from_ball_squared = 64.0f;    // m²: at least 8 m from where the ball comes from
  float behind_deg = 135.0f;          // not further round than this: from "backwards" and from the ball's direction
  float byline_turn_deg = 100.0f;     // from the byline: the ball's way to the place at most this far off the team's
  float long_ball_squared = 484.0f;   // m²: over 22 m ...
  float long_ball_turn_deg = 55.0f;   // ... a place further than this off the team's way must be on the ball's side (0x1404F6700)
  float chosen_man_m_squared = 25.0f; // m²: the man of the team record is not counted while further than 5 m from the place
  float crowd_m = 5.0f;               // nobody near the place within this
  float lane_m = 3.0f, lane_deg = 50.0f;  // added to the way's length, and the arc looked at
  float ball_far_squared = 576.0f;    // m²: over 24 m the ball's way is looked at too
  float ball_lane_least_m = 20.0f, ball_lane_share = 0.4f;
  float ball_turn_deg = 100.0f;       // within this of the team's way the lane from the ball must be empty
  float opponent_speed = 23.611112594604492f;  // handed to 0x14069CD40, OPEN
  float goalside_turn_deg = 80.0f;    // an opponent nearer the place than he: this far off the team's way ...
  float goalside_cone_deg = 50.0f;    // ... and this near his own way to the place rules it out
};

inline constexpr Numbers kPes{};

}  // namespace pes::box_point
