// The sizes of the record 0x140A74F00 clears.
#pragma once

#include <cstdint>

namespace pes::chance_record {

struct Numbers {
  static constexpr int kEntries = 20;  // of each of its three lists
  float no_value = -1.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::chance_record
