// The greatest value each of the twelve bytes may have (0x140A6E730).
#pragma once

#include <cstdint>

namespace pes::bounded_copy {

inline constexpr uint8_t kMost[] = {3, 1, 4, 3, 2, 2, 1, 1, 1, 1, 2, 1};

}  // namespace pes::bounded_copy
