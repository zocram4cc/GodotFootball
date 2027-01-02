// Every number of the point to a side (0x1405BA100). The values are PES 2021's. Metres, degrees, seconds.
#pragma once

namespace pes::side_step_point {

struct Numbers {
  float line_half_length = 20;   // the line through the record's point, along the input's heading
  float weight_from = 0.5f, weight_full = 4, weight_over = 3.5f;  // how far along that line counts
  float pace_m = 100, pace_s = 11.25f, weight_when_fast = 0.699999988f;
  float reach = 1.2f;            // so near the line (plus the weight) the side may be chosen anew
  int doing_that_keeps = 5;      // of the byte +0x40 of what his body does (OPEN)
  float on_the_line_squared = 0.25f;
  float slow_pace_s = 27.6f;     // slower than 100 m in so long, and
  float facing_away = 135;       // not facing so far from the side: the side of the record's heading
  float side = 90;               // the point lies this far off the input's heading
  float no_speed = 1.1920929e-7f;
  float already_there_squared = 1;
};

inline constexpr Numbers kPes{};

}  // namespace pes::side_step_point
