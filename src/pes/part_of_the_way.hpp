// Between two numbers as PES reckons it: it multiplies by 100 and divides by it again, which rounds.
#pragma once

namespace pes {

inline float PercentOfTheWay(float from, float to, float percent) { return from + (to - from) * percent / 100.0f; }
inline float PartOfTheWay(float from, float to, float share) { return PercentOfTheWay(from, to, share * 100.0f); }

}  // namespace pes
