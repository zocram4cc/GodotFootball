// The bits and numbers of 0x140678F10.
#pragma once
#include <cstdint>

namespace pes::meet_code {

struct Numbers {
  uint32_t without_switch = 2, with_switch = 1;  // by the team's switch at +0x255
  uint32_t from_behind_bit = 1u << 7, on_the_way_bit = 1u << 15, late_bit = 1u << 8;
  float against_deg = 135.0f;                    // the ball running further than this off his side's direction reversed
  float behind_share = 0.5f, reach = 10.0f;      // handed to 0x140A8FF10
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::meet_code
