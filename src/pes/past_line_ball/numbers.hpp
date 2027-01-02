// The numbers of 0x14058EC10.
#pragma once

namespace pes::past_line_ball {

struct Numbers {
  float other_within = 13.0f;    // 0x140A4DCC0 under this for the other side: no
  float past_end_m = 1.0f;       // the ball at least this past pitch +0x18 along
  float short_of_far_m = 0.5f;   // and no farther than this short of the pitch's first float
  int action = 59;
  float least_result = -1.0f;    // the result's +0x4C under this ends the looking
};

}  // namespace pes::past_line_ball
