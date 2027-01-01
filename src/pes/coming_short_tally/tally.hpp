// PES 0x140923E90 (asked by 0x14092BD60): counts, by the side's setting, that a man of the side without the restart (INF) is coming
// for the ball. At most one a call.
#pragma once

#include "numbers.hpp"

namespace pes::coming_short_tally {

template <class Side>
void Tally(Side& side) {
  if (!side.MayBeCounted()) return;
  if (side.LookUpTheSetting() == kNumbers.side_setting_out) return;
  for (int k = 0; k < kNumbers.team; ++k) {
    if (!side.IsOnThePitch(k) || !side.IsActive(k)) continue;
    const int motion = side.Motion();
    if (motion != kNumbers.motion_a && motion != kNumbers.motion_b) continue;
    const int setting = side.LookUpTheSetting();
    if (setting == kNumbers.side_setting_first) side.CountFirst();
    if (setting == kNumbers.side_setting_second) side.CountSecond();
    return;
  }
}

}  // namespace pes::coming_short_tally
