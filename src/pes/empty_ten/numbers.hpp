// An empty list of ten, as PES's 0x1421224C0 makes it: who (255: nobody) and a second number (4; OPEN what it says).
#pragma once
#include <cstdint>

namespace pes::empty_ten {

inline constexpr int kPlaces = 10;
inline constexpr int32_t kNobody = 255, kSecond = 4;

}  // namespace pes::empty_ten
