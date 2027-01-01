// The numbers of eight short functions (0x14050F560 to 0x140512CA0).
#pragma once

#include <cstdint>

namespace pes::small_fields {

struct Numbers {
  uint32_t no_man = 255, fresh_b4 = 24;  // what a cleared object holds
  uint64_t fresh_b8 = 24;
  int opened_by = 5, looked_back = 5;    // event kind 5 followed by one of 1, 2, 3, 16 (OPEN names)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::small_fields
