// The rules of 0x140616CB0, each named after what it tests.
#pragma once

#include "numbers.hpp"

namespace pes::across_from_ball {

inline bool AcrossTheRightDistance(float across) { return !(across > kNumbers.across_most_m) && !(kNumbers.across_least_m > across); }

// The side of him the ball is on, across the pitch.
inline float SideOf(float from_him) { return 0.f > from_him ? -1.f : 1.f; }

}  // namespace pes::across_from_ball
