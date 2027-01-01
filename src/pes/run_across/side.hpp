// The small sums of "is his way across open".
#pragma once
#include <cmath>

namespace pes::run_across {

// Do the two lie on the same side, across the pitch, of `from`?
inline bool SameSide(float a, float b, float from) { return (0 <= a - from) == (0 <= b - from); }

}  // namespace pes::run_across
