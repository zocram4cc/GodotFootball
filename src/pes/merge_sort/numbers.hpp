// The sizes of PES's merge sort of 24-byte records (0x14063B1F0).
#pragma once
#include <cstdint>

namespace pes::merge_sort {

struct Numbers {
  int64_t run = 32;          // records sorted by insertion first
  uint64_t record = 24;      // bytes
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::merge_sort
