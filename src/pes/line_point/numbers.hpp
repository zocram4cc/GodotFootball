// The numbers of 0x14059B180. Metres, seconds, degrees.
#pragma once

namespace pes::line_point {

struct Numbers {
  float ahead_s = 0.5f;               // where his motion has him then
  float free_step_m = 5.0f;           // off the line, away from the bearing of his line with the defence
  float wide_of_goal_area_m = 6.0f;   // "inside": from the goal area's side to this far beyond it the point is drawn in
  float in_from_touch_m = 10.0f;      // "wide": this far inside the touchline
  float beside_goal_area_m = 6.5f;    // "half space": this far outside the goal area's side
  float ball_side_share_m = 8.0f;     // "with the ball": this much across from the ball for a side of 1
  float most_in_from_touch_m = 8.0f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::line_point
