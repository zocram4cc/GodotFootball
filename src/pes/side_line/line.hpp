// The line marking asks of a side (PES 0x14062ACF0): where 0x14062ADE0 puts it, moved by a setting of the side.
#pragma once

#include "numbers.hpp"

namespace pes::side_line {

template <class Side>
float Line(Side& side) {
  side.AskFirst();
  side.LookUpTheSide();
  float line = side.IsHeldAtTheEnd() || side.IsEarly(kNumbers.early_s) ? side.FieldEnd() : side.Computed();
  switch (side.Setting()) {
    case 0: return line + kNumbers.setting_0;
    case 1: return line + kNumbers.setting_1;
    case 3: return line + kNumbers.setting_3;
    case 4: return line + kNumbers.setting_4;
    default: return line;
  }
}

}  // namespace pes::side_line
