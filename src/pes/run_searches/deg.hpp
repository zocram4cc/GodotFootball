// PES's degrees of a direction on the ground.
#pragma once
#include <cmath>

#include "searches.hpp"

namespace pes::run_searches {

// 0 to 360 once wrapped; PES leaves the wrap out where nothing asks for it.
inline float Towards(Match& m, float dx, float dz) {
  constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.295780181884766f;
  float radians = m.Atan2(dx, dz);
  if (0.0f > radians) radians += kTurn;
  return radians * kDegrees;
}

}  // namespace pes::run_searches
