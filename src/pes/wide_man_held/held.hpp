// PES 0x1405A9820 (asked by 0x14059B180; INF name): a man out wide, with nobody within 2 m, who has no room ahead.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::wide_man_held {

template <class Man>
bool IsHeld(Man& he) {
  if (!he.MayBeAsked()) return false;
  if (he.FieldWide() - kNumbers.short_of_wide > std::fabs(he.HisZ())) return false;
  if (he.IsAnOpponentWithin(kNumbers.opponent_within)) return false;
  return !he.SeesRoom(kNumbers.look_half, kNumbers.look_far);
}

}  // namespace pes::wide_man_held
