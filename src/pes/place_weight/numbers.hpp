#pragma once
#include <cstdint>

namespace pes::place_weight {

struct Numbers {
  // Along the side's way: 0 up to 1 m past the field's +0x18 line seen from the middle, 1 from 11 m.
  float along_from_m = 1.0f, along_to_m = 11.0f;
  float across_from_m = 5.0f;  // across: 0 to 5 m, 1 at the field's +0x1C
  // What 0x140A72FB0 is given for the ball.
  uint8_t ball_kind = 12;
  float ball_reach_m = 6.0f;
};

}  // namespace pes::place_weight
