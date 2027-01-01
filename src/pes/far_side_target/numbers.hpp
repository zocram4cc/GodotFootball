// The numbers of 0x14061B660 (metres).
#pragma once

#include <cstdint>

namespace pes::far_side_target {

struct Numbers {
  int role_38 = 38, role_kind_5 = 5;      // OPEN: the side's per-man entries +0xA2A0 and +0x288
  float wide_margin = 1.5f;               // beyond field +0x14 he counts as out wide
  int attribute_49 = 49, attribute_49_from = 190, attribute_29 = 29, attribute_29_from = 80;  // OPEN which (190: INF height, cm)
  float short_of_end = 2.f;               // of field +0x18
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::far_side_target
