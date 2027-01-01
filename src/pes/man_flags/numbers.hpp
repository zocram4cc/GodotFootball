#pragma once
#include <cstdint>

namespace pes::man_flags {

struct Numbers {
  uint32_t at_once_frames = 5, late_seconds = 3;  // of the match's +0x11A8
  float opponent_m = 40.0f;                       // what 0x14044E0D0 says of him
  float facing_degrees = 120.0f, near_m2 = 625.0f, turned_away_near_m2 = 25.0f;
};

}  // namespace pes::man_flags
