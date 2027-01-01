// The stage of the man on the ball (0x1421197B0's rules). No address of PES's here.
#pragma once

namespace pes::carrier_stage {

// OPEN what PES calls them; kept as it numbers them.
enum Stage : int { kFree = 0, kOrdinary = 1, kPressed = 2, kAdvanced = 3, kTurned = 4 };

inline constexpr float kTurnedBack_deg = 100.0f, kDefenderRoom = 10.0f, kAheadBy_m = 30.0f;
inline constexpr float kLookLength = 60.0f, kLookWidth = 3.0f;  // of the first look for opponents
inline constexpr float kConeLength = 100.0f, kCone_deg = 90.0f, kConeNear = 5.0f;  // of the second
inline constexpr int kEnoughOfThem = 2;  // opponents in the second look, above which he is not pressed
inline constexpr int kPhaseLate = 3, kPhaseExtra = 7, kLateFrom = 40, kExtraFrom = 10;  // the period and its minute
inline constexpr int kHandful = 3;

inline float Wrapped(float a) { return 0.0f > a ? a + 360.0f : a >= 360.0f ? a - 360.0f : a; }
// Behind on the count PES keeps at 5 and late in the period.
inline bool ChasingLate(int phase, unsigned minute) {
  return (phase == kPhaseLate && minute >= kLateFrom) || (phase == kPhaseExtra && minute >= kExtraFrom);
}

}  // namespace pes::carrier_stage
