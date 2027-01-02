// The velocity a man is reckoned with: his own, but the speed asked for, the way he faces, when he stands or is still slower than it setting off.
#pragma once
#include "numbers.hpp"

namespace pes::man_velocity {

// `vx`, `vz` his velocity on the ground.
inline bool GoesTheWayHeFaces(int state, float vx, float vz, float speed) {
  if (state == kFromAStand) return true;
  return state == kSettingOff && speed * speed > vz * vz + vx * vx;
}

}  // namespace pes::man_velocity
