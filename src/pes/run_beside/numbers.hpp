// The numbers of 0x140603370, PES's own. Metres; x along the side's attack after `forward`, z across.
#pragma once

#include <cstdint>

namespace pes::run_beside {

// Whether he and the mate are placed for it.
inline constexpr float kShortOfBox_m = 2.0f, kAcross_m = 12.0f, kAlong_m = 18.0f, kPastMate_m = 3.0f;
// Where he stands against the lines.
inline constexpr float kOffside_m = -20.0f, kOwnLine_m = -15.0f, kAlreadyThere_m = -7.0f;
// The place: wide of the mate, not too far from the ball.
inline constexpr float kWideOfMate_m = 7.5f, kApartAtLeast_m = 9.0f, kFromBall_m = 11.0f;
// Room.
inline constexpr float kPlaceCone_deg = 360.0f, kPlaceRadius_m = 8.0f, kWayCone_deg = 40.0f, kPastPlace_m = 5.0f;
inline constexpr float kTurn_rad = 6.2831854820251465f, kDegrees = 57.2957763671875f;
// The order.
inline constexpr int32_t kOrderUnknown20 = 255;
inline constexpr uint8_t kOrderUnknown28 = 95, kOrderUnknown30 = 2, kOrderUnknown38 = 1;

}  // namespace pes::run_beside
