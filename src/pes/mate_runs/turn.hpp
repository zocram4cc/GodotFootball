// The small sums of "is a mate already on his way".
#pragma once
#include <cmath>

namespace pes::mate_runs {

// Degrees between a bearing in any turn and another angle, as PES takes them: 0 to 180 for sane arguments.
inline float OffTheMotion(float bearing, float motion) {
  float turned = bearing;
  if (0 > bearing) turned = bearing + 360.0f;
  else if (!(bearing < 360.0f)) turned = bearing - 360.0f;
  float off = turned - motion;
  if (!(std::abs(off) <= 180.0f)) off -= (0 <= off ? 1.0f : -1.0f) * 360.0f;
  return std::abs(off);
}

}  // namespace pes::mate_runs
