// The numbers of 0x14062FF60.
#pragma once

#include <cstdint>

namespace pes::cover_still_due {

struct Numbers {
  float own_end_margin = 5.f;  // m from the own end (field +0x18) the record's x has to stay
  int record_kind_1 = 1, ask_0 = 0, ask_1 = 1;  // OPEN
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::cover_still_due
