// The numbers of 0x14068A8C0, PES's own. Metres and degrees.
#pragma once

namespace pes::open_ahead {

inline constexpr float kPastTouchline_m = 2.0f, kOffLine_m = -2.0f, kBallWithin2 = 729.0f, kPasserFree = 12.25f, kViewCone_deg = 80.0f,
                       kViewReach_m = 6.5f, kNearEnough = 10.24000072479248f, kBehindCone_deg = 82.0f;
inline constexpr int kNearest = 4;
inline constexpr float kTurn_rad = 6.2831854820251465f, kDegrees = 57.2957763671875f;

}  // namespace pes::open_ahead
