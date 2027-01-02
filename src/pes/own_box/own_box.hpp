// Is a man in a side's own penalty area? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cmath>

namespace pes::own_box {

struct Area {
  float half_length, box_line, box_half_width;  // metres: of the pitch, from the middle to the area's front line, of the area
};

// `way` is where the side attacks, +1 or -1 along x. On the lines counts as inside.
inline bool IsInOwnPenaltyArea(float x, float z, const Area& a, int way) {
  if (std::fabs(z) > a.box_half_width) return false;
  if (a.box_line > std::fabs(x) || std::fabs(x) > a.half_length) return false;
  return way == 1 ? !(0 <= x || std::isnan(x)) : 0 <= x || std::isnan(x);
}

}  // namespace pes::own_box
