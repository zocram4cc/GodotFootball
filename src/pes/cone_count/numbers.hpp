// The numbers of the count of the other side's men in a cone (0x140A4E3F0).
#pragma once
#include <cstdint>

namespace pes::cone_count {

struct Numbers {
  float widening = 2.0f;  // handed to 0x140A4C4E0 with the cone's half angle; OPEN
};

inline constexpr Numbers kStock{};

}  // namespace pes::cone_count
