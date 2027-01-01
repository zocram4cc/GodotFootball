#pragma once

namespace pes::area_ball {

struct Numbers {
  int of_ours = 3;                  // the first number of the ball's record
  int at_once_a = 3, at_once_b = 4;  // its +0x40: yes without looking
  int looked_a = 4, looked_b = 5;    // its +0x1C: looked at where the ball is
};

}  // namespace pes::area_ball
