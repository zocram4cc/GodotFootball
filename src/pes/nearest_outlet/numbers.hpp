// The numbers of 0x140611EE0, PES's own. Metres and degrees.
#pragma once

#include <cstdint>

namespace pes::nearest_outlet {

inline constexpr float kWithin2 = 484.0f, kAngle_deg = 70.0f, kAlong_m = 9.0f, kAcross_m = 3.0f;

inline bool OfTheRoles(int32_t role) { return ((role - 3) & ~3) == 0 && role != 5; }  // 3, 4 and 6

}  // namespace pes::nearest_outlet
