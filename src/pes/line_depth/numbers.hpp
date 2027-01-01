// Every number of the depth a man of the line is given (0x140622A80). Metres, degrees, seconds; "ahead" is toward the goal the side attacks.
#pragma once

namespace pes::line_depth {

struct Numbers {
  float predict_s = 0.1f;
  float behind_margin_m = 4.0f;        // the line stays so far behind what bounds it, but not at a restart of kind 5
  float order_margin_m = 5.0f;         // and so much more with the team instructions 0x0B, 0x0C or 0x0E
  float holder_past_m = 5.0f;
  float marker_squared = 36.0f, marker_deg = 60.0f;  // an own man within this and on the goal side of the man on the ball
  float ball_clear_m = 5.0f;
  float margin_set_piece_m = 8.0f, margin_order_m = 6.0f, margin_order_kicking_m = 9.0f, margin_order_marked_m = 12.0f;
  float margin_marked_m = 8.0f, margin_extra_m = 2.0f;
  float ramp_low_m = 30.0f, ramp_high_m = 15.0f;  // over the height 0x140625A70 gives
  float reaction_s = 0.8f;
  float wide_slack_m = 5.0f;
  float near_goal_m = 10.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::line_depth
