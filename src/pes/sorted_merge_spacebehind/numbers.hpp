// The size of what 0x14063B090 merges.
#pragma once
#include <cstdint>

namespace pes::sorted_merge {

struct Numbers {
  uint64_t entry_bytes = 24;  // two ints, an int, and three ints
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::sorted_merge
