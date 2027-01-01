// The numbers of 0x140A534A0. The side's per-man entries are PES's.
#pragma once

#include <cstdint>

namespace pes::second_line_allowed {

struct Numbers {
  uint32_t role_always = 34, role_flagged_up_to = 1;  // of +0xA2A0 (OPEN which roles)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::second_line_allowed
