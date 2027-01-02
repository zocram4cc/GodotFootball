// Does a human's pad hold a man of this side, with its setting (pads +0x10E8; INF the assistance level) at most `at_most`?
// PES 0x140A55D40.
#pragma once

#include "numbers.hpp"

namespace pes::pad_on_side {

template <class Pads>
bool Holds(Pads& pads, int side, int at_most) {
  for (int k = 0; k < kNumbers.pads; ++k) {
    if (!pads.IsAPersonsWithAMan(k) || pads.SideOfItsMan(k) != side) continue;
    int setting = pads.Setting(k);
    if (setting == kNumbers.ask_the_pad) setting = pads.ItsOwnSetting(k);
    if (setting <= at_most) return true;
  }
  return false;
}

}  // namespace pes::pad_on_side
