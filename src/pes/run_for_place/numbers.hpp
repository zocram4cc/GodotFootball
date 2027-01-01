// The numbers of 0x1405AB380, PES's own. Metres, seconds, degrees.
#pragma once

#include <cstdint>

namespace pes::run_for_place {

inline constexpr float kPastTouchline_m = 2.0f, kBallUpfield_m = 15.0f, kFacing_deg = 60.0f;
inline constexpr float kAlreadyPast_m = -10.0f, kBallPastMe_m = -3.0f;
inline constexpr float kRunAtLeast_s = 0.2f, kSettled_s = 0.5f, kHalf = 0.5f, kRunLong_s = 1.0f;
inline constexpr float kAcrossApart_m = 7.0f, kReachAtMost = 55.0f, kReachNear = 20.0f, kPast_m = -3.5f, kWide_m = 12.0f, kBallNear2 = 144.0f,
                       kPastBall_m = -7.0f, kCone_deg = 40.0f, kConeReach_m = 10.0f;
inline constexpr int32_t kTheRun = 30;
inline constexpr uint8_t kGivesUp = 25;  // of a mate's record (0x140A580A0): with such a man on the run the answer is no

}  // namespace pes::run_for_place
