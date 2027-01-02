// Degrees as PES turns them.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::keeper_clear_way {

inline float InOneTurn(float deg, float turn = 360.0f) {
  if (0.0f > deg) return deg + turn;
  if (deg >= turn) return deg - turn;
  return deg;
}

// The shorter way round for a difference of two headings.
inline float ShortWay(float deg) {
  if (std::fabs(deg) > 180.0f) deg -= (0.0f <= deg ? 1.0f : -1.0f) * 360.0f;
  return deg;
}

}  // namespace pes::keeper_clear_way
