// Where the man on the ball's brain holds each of its 25 thoughts (PES's 0x1421105B0, a switch): byte offsets inside the brain, by kind.
#pragma once
#include <cstdint>

namespace pes::thought_of_kind {

inline constexpr uint32_t kKinds = 25;
inline constexpr uint16_t kThoughtAt[kKinds] = {0x3678, 0x36C0, 0x3700, 0x3740, 0x3780, 0x37C8, 0x3808, 0x3848, 0x3888, 0x38C8, 0x3918, 0x3958, 0x3998,
                                                0x39E0, 0x3A20, 0x3A60, 0x33A0, 0x3AC8, 0x3D00, 0x3B30, 0x3C70, 0x3CB8, 0x3D40, 0x3D88, 0x3DD0};

}  // namespace pes::thought_of_kind
