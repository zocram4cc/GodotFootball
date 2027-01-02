// The size of the records 0x14063B300 merges.
#pragma once

#include <cstdint>

namespace pes::merge_records {

struct Numbers {
  static constexpr uint64_t kBytes = 24;  // one record
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::merge_records
