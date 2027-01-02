#include "follow.hpp"

#include <cmath>

namespace pes::motion_follow {

float Ramp(float value, float from, float to) {
  if (from >= value) return 0;
  return value >= to ? 1.0f : (value - from) / (to - from);
}

float OfHisPace(float kmh, const Numbers& n) {
  if (n.slow >= kmh || kmh >= n.fast) return 1;
  if (kmh >= n.calm_from && n.calm_to >= kmh) return 0;
  if (n.calm_from > kmh) return (kmh - n.calm_from) / (n.slow - n.calm_from);
  return (kmh - n.calm_to) / (n.fast - n.calm_to);
}

float OffBy(float from, float to) {
  constexpr float kHalf = 180, kTurn = 360;
  float d = from - to;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return float(std::abs(double(d)));
}

float Nearness(float metres, float pace, const Numbers& n) {
  const float far = pace * n.far_a + n.far_b, near = pace * n.near_a + n.near_b;
  if (near >= metres) return 1;
  return metres >= far ? 0.0f : (metres - far) / (near - far);
}

int Towards(int part, float goal, float how_much) {
  const float at = float(part);
  return int((goal - at) * (how_much * 100) / 100 + at);
}

}  // namespace pes::motion_follow
