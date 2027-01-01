// The numbers of 0x142118700, PES's own. Metres and degrees.
#pragma once

#include <cstdint>

namespace pes::room_on_line {

// How far ahead he is taken to move: nothing at 1 m from the point, the whole of the frames at 30 m.
inline constexpr float kNear_m = 1.0f, kFar_m = 30.0f, kSpan_m = 29.0f;
inline constexpr float kTurn = 360.0f, kHalfTurn = 180.0f, kInFront_deg = 90.0f;
// The lane behind the point.
inline constexpr float kLaneStart_m = 1.0f, kLaneShort_m = 2.0f, kLaneLength_m = 10.0f, kLaneWidth_m = 5.0f;
// Standing on the line.
inline constexpr float kOnLine_m = 1.5f, kWidth_m = 1.0f, kWiderWidth_m = 1.5f;
inline constexpr uint32_t kWiderFrom = 51, kWiderSpan = 1;  // of the man's body +0x5D0
// The room left.
inline constexpr float kTooShort_m = 0.2f, kShare = 0.6000000238418579f, kShortShare = 0.30000001192092896f, kBesideFrom_deg = 45.0f,
                       kBesideAll_deg = 90.0f, kPerCent = 100.0f;

}  // namespace pes::room_on_line
