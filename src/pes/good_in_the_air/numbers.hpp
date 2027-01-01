#pragma once

#include <cstdint>

namespace pes::good_in_the_air {

struct Numbers {
  int height = 49, heading = 29;  // of the player's list: his height in cm; 29 is read as heading (INF)
  uint8_t tall_cm = 190;          // this tall is enough
  uint8_t heads_above = 85;       // so is this good
  int cards[2] = {2, 3};          // so is one of these two of 0x140A64030 (OPEN which)
};

}  // namespace pes::good_in_the_air
