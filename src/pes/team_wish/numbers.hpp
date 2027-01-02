// The numbers of 0x14092BBB0.
#pragma once

#include <cstdint>

namespace pes::team_wish {

struct Numbers {
  int state = 3, when_ruled_out = 30;  // the word written where 0x140A638C0 and 0x1406EBF80 both say yes
  int no_wish = 51;
  float lasts_s = 100.0f;
};

}  // namespace pes::team_wish
