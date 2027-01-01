// May a man in certain motions still head for a place (0x140593D10). Degrees.
#pragma once

namespace pes::turn_to_place {

struct Numbers {
  int first_motion = 2, last_motion = 3;  // only these are looked at (PES's motion ids)
  float behind = 135;                     // off where he runs: from here on the place is behind him
  int phase_no = 2;                       // of the motion: then he may not
};
inline constexpr Numbers kPes{};

}  // namespace pes::turn_to_place
