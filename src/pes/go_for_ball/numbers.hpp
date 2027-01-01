// The numbers of "may he go for the ball" (0x1421162C0), each PES's own. Ticks unless named.
#pragma once

namespace pes::go_for_ball {

struct Numbers {
  float too_late = 250.0f;           // as far as the flight is kept
  float too_late_s = 3.3f;
  float asked_share = 0.65f;         // of his ticks, with the flag
  float past_line_asked_m = 1.2f, past_line_m = 0.8f, clearly_out_m = 3.0f, post_m = 0.10868593f;
  float over_bar_m = 1.5f, beside_post_m = 0.5f, past_touch_m = 1.0f;
  float pace_plain = 1.2f, pace_bit20 = 1.3f, pace_bit19 = 1.1f;  // the two bits of 0x14124DAD0's answer (OPEN)
  float unit_asked = 0.71f, unit_near = 0.4f, unit_soon_s = 1.2f, unit_early_s = 0.8f;
  int state_asked_ahead = 67;        // for 0x140507770
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::go_for_ball
