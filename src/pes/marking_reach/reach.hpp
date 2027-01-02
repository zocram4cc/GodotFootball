// How far a marker reaches for a man (0x140529330's rule), in metres. No address of PES's in the rules.
#pragma once

namespace pes::marking_reach {

inline constexpr float kLong_m = 35.0f, kShort_m = 20.0f;
inline constexpr int kOrderOfSide = 13, kOrderOnHim = 14;  // of the coach's (OPEN which two)
inline constexpr int kAnySubject = 255, kEnough = 3;

}  // namespace pes::marking_reach
