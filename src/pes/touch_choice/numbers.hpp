// The numbers of 0x1421139A0. Metres and seconds.
#pragma once

namespace pes::touch_choice {

struct Numbers {
  float ball_high_m = 0.2f;            // a ball lower than this counts as on the ground
  float closing_m = 6500.0f;           // over (frames a second * 3600): the bound on what 0x140A57650 answers, OPEN its unit
  float near_box_m = 1.6f;             // how far outside the box the aim still counts
  float near_box_pressed_m = 1.0f;     // when 0x140477130 answers less than `pressed`
  float pass_box_m = 2.5f;             // the same, with the ball still to come
  float pressed = 5.0f;                // 0x140477130, OPEN what it measures
  float cue_pressed = 10.0f;
  float pass_box_side_m = 0.5f;        // off the box's half width besides the margin, with the ball still to come
  float behind_box_m = 1.0f;           // past the box line, how far the ball to come may still be
  float seconds_an_hour = 3600.0f;
  float ball_radius_m = 0.10868593f;
  float wait_least_s = 0.2f;           // after the delay, less than this is not waited
  int wait_most_frames = 250;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::touch_choice
