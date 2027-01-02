// Is a place inside the penalty box a side attacks from or defends (0x140A4C7A0)? No numbers of its own: the field gives them.
#pragma once
#include <cmath>

namespace pes::in_box {

// World: BoxHalfWidth(), BoxLine(), HalfLength(), SidesDirection().
template <typename World>
bool IsInTheSidesBox(World& he, float x, float z) {
  if (std::fabs(z) > he.BoxHalfWidth()) return false;
  const float out = std::fabs(x);
  if (he.BoxLine() > out || out > he.HalfLength()) return false;
  // A side of direction 1 has the box on the negative end, any other on the positive; PES lets an unordered x through as positive.
  if (he.SidesDirection() != 1) return !(0.0f > x);
  return 0.0f > x;
}

}  // namespace pes::in_box
