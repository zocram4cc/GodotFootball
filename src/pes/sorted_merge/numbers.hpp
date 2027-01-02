#pragma once

#include <cstdint>

namespace pes::sorted_merge {

struct Numbers {
  int64_t by_insertion = 32;  // so few are sorted in place
  uint64_t entry_bytes = 24;  // of one entry of what is sorted
};

}  // namespace pes::sorted_merge
