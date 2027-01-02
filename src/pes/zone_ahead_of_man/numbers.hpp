// The room PES's 0x14063E270 takes on its stack for the zone it builds and judges.
#pragma once
#include <cstdint>

namespace pes::zone_ahead_of_man {

inline constexpr uint64_t kPoint = 0x30, kWhoseView = 0x40, kAreas = 0xA0, kZone = 0x250, kAreaBytes = 28;
inline constexpr int kAreaCount = 15;

}  // namespace pes::zone_ahead_of_man
