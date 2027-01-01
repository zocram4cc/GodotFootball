// The numbers of 0x140697050: the way a man is turned (degrees) for a run or a ball.
#pragma once

namespace pes::run_facing {

struct Numbers {
  float full_deg = 360.0f, half_deg = 180.0f;
  float full_rad = 6.2831854820251465f, degrees = 57.2957763671875f;
  float weight = 100.0f;  // of the way to his own goal against straight back; all of it in the stock program
  float forced_turn_deg = 110.0f;
  int skip_order = 51;  // a man with this order is not turned
  float list_limit = 256.0f;
  float mate_across_m = 12.0f;
  // How far forward: 0 to 1
  float past_line_from_m = 10.0f, past_line_to_m = 30.0f;  // the ball past his team's line
  float ball_from_share = -0.5f, ball_to_share = 0.20000000298023224f;  // of the half length, with no mate level
  // The turn off the way of attack: from 65 degrees to 85
  float turn_deg = 65.0f, turn_more_deg = 20.0f;
};

}  // namespace pes::run_facing
