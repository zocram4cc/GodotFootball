// The numbers of "is he in on the restart" (0x14052F370); PES's values.
#pragma once
#include <cstdint>

namespace pes::near_restart {

struct Numbers {
  uint32_t play_state = 3, restart_kind = 4;  // OPEN: their names
  uint32_t kind_that_counts = 45;             // the other side's newest event of the man in his place; OPEN
  float within_m2 = 900.0f;
};

}  // namespace pes::near_restart
