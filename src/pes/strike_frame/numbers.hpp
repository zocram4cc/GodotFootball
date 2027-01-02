// The numbers of 0x140587F40. Metres, seconds, degrees.
#pragma once

namespace pes::strike_frame {

struct Numbers {
  float most_turned_deg = 90.0f;        // his body off the way back from the line given to him
  float most_ball_kmh = 70.0f;          // of what 0x140A57650 answers, taken as a speed
  float sharp_deg = 15.0f, across_deg = 10.0f;
  float fast_ball_kmh = 30.0f, fast_ball_angle_deg = 112.5f;
  float past_box_line_m = 0.5f;         // the ball must be this far inside the box
  float front_deg = 45.0f, side_deg = 110.0f, back_deg = 135.0f;  // which of four sectors the ball comes to him in
  float pressed = 10.0f;                // 0x140477130 above this: the run-up must lead to the ball
  float course_deg = 45.0f;
  float late_s = 0.11f;                 // a kick this late is waited out before the next try
  int action_kind = 56;                 // what PES asks its two rules for
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::strike_frame
