// The numbers of 0x140592FD0, as PES has them. A "slot" and its "value" are the caller's; OPEN: their units.
#pragma once
#include <cstdint>

namespace pes::arrival_slot {

struct Numbers {
  uint8_t least = 15, least_when_special = 30;  // below this value the answer is no
  uint8_t around = 2, around_when_special = 1;  // slots looked at on each side
  int from_line = 7;                            // the man's line id from which the run into the box is asked (INF)
  float box_short_m = 5.0f;                     // the spot has to lie beyond 5 m short of their box line
  float near_m2 = 225.0f;                       // square metres: man and ball within 15 m of the spot
  uint8_t other_at_the_slot = 85, other_beside_it = 70;  // the others' value in the slots around
  int last_slot = 33;
};
inline constexpr Numbers kPes{};

}  // namespace pes::arrival_slot
