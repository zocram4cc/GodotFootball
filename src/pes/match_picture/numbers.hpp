// Where PES's 0x1405B8A00 reads from: places in its records.
#pragma once
#include <cstdint>

namespace pes::match_picture {

inline constexpr uint64_t kMatchOnPitch = 0x1748, kTeamNumbers = 0xA2A0, kClipKind = 0x01;
inline constexpr uint64_t kMotionFacing = 0x554, kMotionPlace = 0x55C, kMotionVelocity = 0x574;
inline constexpr uint32_t kNobody = 255;

}  // namespace pes::match_picture
