#include "moment.hpp"

#include <cmath>

namespace pes::tackle_moment {

float OffBy(float from, float to) {
  constexpr float kHalf = 180, kTurn = 360;
  float d = from - to;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return float(std::abs(double(d)));
}

float FacingApart(float degrees, const Numbers& n) {
  if (n.same_way_from >= degrees) return 0;
  return degrees >= n.same_way_to ? 1.0f : (degrees - n.same_way_from) / n.widest_margin_divisor;
}

float KmPerHour(float fps, float x, float y, float z) { return fps * 60 * 60 / 1000 * std::sqrt(y * y + x * x + z * z); }

float Squared(float x, float z) { return z * z + x * x; }

}  // namespace pes::tackle_moment
