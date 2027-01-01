// Whether the way from a man to where the ball is meant to go is his to take.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::way_to_target {

inline float Wrapped(float degrees) {
  if (0 > degrees) return degrees + 360;
  if (!(degrees < 360)) return degrees - 360;
  return degrees;
}

template <typename He>
bool IsTheWayHis(He& he, const Numbers& n = kPes) {
  he.Look();
  if (!he.IsShortOfTheTarget(n.short_of_it_m)) return false;  // 0x140A4C720
  const float bearing = he.BearingTo(he.TargetX(), he.TargetZ());
  if (std::abs(he.OffTheAttack(bearing)) > n.off_attack_deg) return false;

  const float goalward = Wrapped(Wrapped(he.BearingOfTheirs() + 180));
  float off = Wrapped(bearing) - goalward;
  if (std::abs(off) > 180) off -= (0 <= off ? 1.0f : -1.0f) * 360;
  const float turned = 0 <= off ? 1.0f : -1.0f, half = 0 <= he.HisZ() ? 1.0f : -1.0f;
  if (!(0 <= float(he.Direction()) * turned * half)) return true;

  const float target_x = he.TargetX(), target_z = he.TargetZ();
  const float beyond = (0 > target_z - he.HisZ() ? -1.0f : 1.0f) * n.aside_m + target_z;
  const float to_there = he.BearingTo(target_x, beyond);
  if (he.SomebodyInTheCone(to_there, n)) return false;
  if (he.SomebodyFurtherOn(to_there, n)) return false;
  return he.UnknownLastWord();  // 0x14059F250
}

}  // namespace pes::way_to_target
