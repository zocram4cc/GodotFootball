// The numbers of 0x140645920, PES's own. Metres, seconds, degrees.
#pragma once

namespace pes::back_to_goal {

inline constexpr float kHeldAtLeast_s = 0.8f, kHalf = 0.5f, kHeadingStep = 0.6944444179534912f, kTurnedBack_deg = 90.0f;
inline constexpr float kPastMe_m = 8.0f, kNear2 = 225.0f, kNarrow_m = 14.0f, kSquare_deg = 85.0f, kAcross_m = 25.0f;

}  // namespace pes::back_to_goal
