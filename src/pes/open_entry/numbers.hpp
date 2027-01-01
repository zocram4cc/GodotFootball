#pragma once

#include <cstdint>

namespace pes::open_entry {

struct Numbers {
  uint32_t last_player = 21;
  int entries = 4;                 // entries of each side
  int kind = 3;                    // what an entry has to be: OPEN
  uint32_t nobody = 255;           // and its second number
  int team_value_a = 11, team_value_b = 12;  // of the side at +0x8CE8: OPEN
  int role_a = 19, role_b = 20;    // of the man at +0x8D28: OPEN
};

}  // namespace pes::open_entry
