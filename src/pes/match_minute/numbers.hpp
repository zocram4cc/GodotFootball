#pragma once
#include <cstdint>

namespace pes::match_minute {

struct Numbers {
  uint32_t half = 45, full = 90, first_extra = 105, second_extra = 120;  // where each period's clock stops, minutes
};

}  // namespace pes::match_minute
