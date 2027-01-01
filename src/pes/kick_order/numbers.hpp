#pragma once
#include <cstdint>

namespace pes::kick_order {

struct Numbers {
  uint32_t special_region_bit = 11;  // of what 0x140A72E70 answers for the place aimed at
  int32_t kind = 5, kind_in_region = 6;  // the order's kind, PES's numbers
};

}  // namespace pes::kick_order
