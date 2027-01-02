#pragma once

#include <cstdint>

namespace pes::director_tick {

struct Numbers {
  int running = 1;                 // of the match at +0x116C
  uint8_t special_kind = 23;       // of the match at +0x1775: which stoppage, OPEN
  float latest_time = 30.f;        // the object's value at +0x624 may be this at most
  float far_away = 100.f;          // x of the point it then looks at
  int asked_first = 2;             // argument of 0x140A6E150: OPEN
  int blend = 3;                   // argument of 0x140A85A70: OPEN
  uint8_t no_extra_pass = 8;       // of the object at +0xC697
};

}  // namespace pes::director_tick
