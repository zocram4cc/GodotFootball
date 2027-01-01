// The sizes of the table 0x140A3B2A0 reads.
#pragma once
#include <cstdint>

namespace pes::man_entry {

struct Numbers {
  uint32_t entries = 40;       // of the side's entries
  uint64_t entry_bytes = 296;  // each
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::man_entry
