#pragma once

#include <cstdint>

namespace pes::man_view {

struct Numbers {
  int32_t asked = 20;    // what 0x1409F8A50 is asked with at +0x24: OPEN
  uint16_t first = 1;    // and at +0x38: OPEN
};

}  // namespace pes::man_view
