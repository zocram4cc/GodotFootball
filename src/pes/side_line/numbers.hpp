// The numbers of 0x14062ACF0.
#pragma once

#include <cstdint>

namespace pes::side_line {

struct Numbers {
  uint32_t early_s = 7;  // s: 0x140A74EC0's tick count below this holds the line at the field's +0
  // m moved by the side's setting (+0xB8A4: 0, 1, 3 or 4; 2 moves nothing)
  float setting_0 = -40.f, setting_1 = -30.f, setting_3 = 20.f, setting_4 = 30.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::side_line
