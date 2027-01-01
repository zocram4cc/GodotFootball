// The numbers of 0x1405A6910, PES's own. Metres and degrees.
#pragma once

#include <cstdint>

namespace pes::gap_pass {

inline constexpr float kCentral_m = 12.0f, kPastBox_m = 5.0f, kNear2 = 64.0f, kPlaceAngle_deg = 35.0f, kAcrossAtLeast_m = 6.0f,
                       kAcrossAtMost_m = 18.0f, kPastBall_m = -8.0f, kBallAngle_deg = 55.0f, kNone = 1000.0f, kFound = 500.0f,
                       kGapAtLeast_m = 1.5f;
inline constexpr int32_t kFirstForwardRole = 7, kAskedOfOthers = 9;

}  // namespace pes::gap_pass
