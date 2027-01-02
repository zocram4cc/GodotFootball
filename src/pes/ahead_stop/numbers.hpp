// The numbers of the end of a run ahead of the ball. PES's own values. Lengths are metres, angles degrees.
#pragma once

namespace pes::ahead_stop {

struct Numbers {
  float small_value = 100;     // the record's +0x18 under it with flag 1 (OPEN what the value is)
  float large_value = 400;     // above it: over
  float ahead_cone = 35;       // from the ball to him, no further off our attack
  float line_margin = -1;      // 0x140A4C720 against their line
  float line_of_them_margin = 0;  // and against 0x140A513A0's line (OPEN)
  float marked_squared = 3.2399998f;   // squared metres: their nearest
  float way_cone = 130, way_reach = 7.5f;  // 0x140A4FEA0 from the ball: one of them that way
  float carrier_turned = 95;   // the man on the ball facing further from him
  float at_the_ball = 42.25f;  // squared metres
};

}  // namespace pes::ahead_stop
