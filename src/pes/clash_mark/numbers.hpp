// The numbers of 0x1405B6D40: a mark, one byte, of what one man does against another. The action numbers are byte 1 of 0x140A48910's record.
#pragma once

namespace pes::clash_mark {

struct Numbers {
  // The other man's action.
  int his_13 = 30, his_full = 35, by_44_two = 5, by_44_three = 15, by_44_other = 25;
  // Mine on top.
  int mine_16 = 5;
  int mine_17_full = 15, mine_17_13 = 12, mine_17_44 = 8, mine_17_else = 10;
  int held = 30;                    // 0x140A58830 or a full action of his, and 0x1405B7390, with my action 17
  // Right after an event of kind 6 or 7 by me: up to `turned` for where he is turned.
  float turned = 30.0f;
  float ball_from_deg = 22.5f, ball_to_deg = 45.0f;
  float me_from_deg = 45.0f, me_to_deg = 60.0f, me_span_deg = 15.0f;
  // His +0x44 of 3: up to `far_from_ball` more from 2 to 3 m of his +0x64 to the ball.
  float ball_from_m = 2.0f, ball_to_m = 3.0f, far_from_ball = 20.0f;
};

}  // namespace pes::clash_mark
