// The values 0x14210E5F0 empties its object to.
#pragma once

#include <cstdint>

namespace pes::slots_reset {

struct Numbers {
  static constexpr int kSlots = 25;
  uint64_t two = 2, marker_151 = 151;
  int nobody = 255;
  float minus_one = -1.0f;
};

}  // namespace pes::slots_reset
