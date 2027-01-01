// Is this point one for the play at the analysis' spot (PES 0x140670B80; asked by 0x140664EE0)? Always, until the spot is 5 m short of
// field +0x18; from there the point has to lie inside a width that narrows, or within 14 m of the spot across.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::point_near_play {

// up: the spot along the side's way; deep, end, box: field +0x18, +0x10, +0x14.
inline bool IsNear(float up, float deep, float end, float box, float point_z, float spot_z) {
  const float start = deep - kNumbers.before_deep;
  if (!(start <= up) && up == up) return true;
  float share = 0.f;
  if (!(start >= up)) share = !(up >= end) ? (up - start) / (end - start) : 1.f;
  const float wide = box + kNumbers.outside_box;
  const float width = (box - kNumbers.inside_box - wide) * (share * kNumbers.hundred) / kNumbers.hundred + wide;
  if (width > std::fabs(point_z)) return true;
  return kNumbers.across > std::fabs(spot_z - point_z);
}

}  // namespace pes::point_near_play
