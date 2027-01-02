// Is he level with where the ball is aimed, wide, and straight ahead of it (0x1405AC500)?
#pragma once
#include <cmath>

namespace pes::level_with_aim {

struct Numbers {
  float wide_of_line_m = 2.0f;  // past the field's +0x14 line
  float level_within_m = 6.0f, ahead_within_deg = 30.0f;
};

// World: LooksUp(), HisZ(), FieldLine14(), AimZ(), TurnedFromHeading().
template <typename World>
bool IsLevelWithTheAim(World& he, const Numbers& n = {}) {
  he.LooksUp();
  const float z = he.HisZ();
  if (std::fabs(z) > he.FieldLine14() + n.wide_of_line_m) return false;  // a place that is not a number goes on, as in PES
  if (std::fabs(z - he.AimZ()) > n.level_within_m) return false;
  return !(std::fabs(he.TurnedFromHeading()) > n.ahead_within_deg);
}

}  // namespace pes::level_with_aim
