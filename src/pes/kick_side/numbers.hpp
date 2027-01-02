// The numbers of 0x14211FBF0: is the place on a man's side, with the goal not in front of him.
#pragma once

#include <cstdint>

namespace pes::kick_side {

struct Numbers {
  uint32_t bits = 0x1800;   // of the word at +0xB38; OPEN: which two
  float most_apart_deg = 90.0f;
  int needs = 7;            // of 0x14063E960, outside modes 2 and 3; OPEN: what it names
  int side_of_his = 52;     // of 0x14063D8A0: 0 or 1 (INF: his foot)
  int either = 38, either_at = 3;  // of 0x14063D8A0: at 3 either side will do (INF: the weak foot)
};

}  // namespace pes::kick_side
