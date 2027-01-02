// The numbers of 0x140593E30: may a run go to a spot out wide?
#pragma once

namespace pes::second_line_search {

struct WideSpotNumbers {
  float wide_percent = 80.0f;        // wide begins this far from pitch +0x14 to +0x1C
  int order_that_may = 30;           // with this order and +0x290 of his 2 or 4 he always may
  float path_off_side_deg = 65.0f;   // path +4 this far off "toward his side": he may
  float near_ball_across_m = 8.0f;
  float past_ball_slack_m = 10.0f;
  float pace = 12.899999618530273f;  // handed to 0x14043C430
  float mate_line_slack_m = -14.0f;  // mates are looked at from the goal until one fails this against their line
  float mate_step = 0.6944444179534912f;  // over the frames of a second, handed to 0x140458740 and 0x140A6C6D0
  int order_that_takes = 47;
  float mate_off_heading_deg = 65.0f;
  float mate_fast_share = 0.699999988079071f;
  float end_slack_m = -5.0f;
  float other_side_near_m = 7.0f;
  float path_turn_deg = 35.0f;       // path +8 off path +4
};

}  // namespace pes::second_line_search
