#pragma once
#include <cstdint>

namespace pes::ball_chaser {

struct Numbers {
  // A man of another kind than 0 is taken only while what he does (+0x5D0) is one of these (the table at 0x14050F798).
  uint32_t kind_zero_may[9] = {3, 4, 5, 18, 20, 22, 24, 52, 62};
  int32_t never_motion_a = 17, never_motion_b = 87;
  int flag_overrides_below = 3;  // of the four bit sets: the first three can be passed over with the flag
};

}  // namespace pes::ball_chaser
