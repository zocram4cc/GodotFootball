// The numbers of the place for a man whose own man takes a corner. Values are PES's own, as the program holds them.
#pragma once

namespace pes::corner_near {

struct Numbers {
  float near_up_m = 1.5f;        // from the ball, the way his side attacks
  float near_beyond_m = 3;       // farther out from the middle than the field's line 0x1C (OPEN which), on the ball's flank
  float taken_within_m = 3;      // a mate this near the place has it
  float other_up_m = 6;          // then: so far from the ball
  float other_inside_m = 9;      // and so far inside the touchline
};

}  // namespace pes::corner_near
