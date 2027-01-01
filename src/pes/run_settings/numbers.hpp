// Where the two columns of PES's settings record 195 stand (0x140612660).
#pragma once
#include <cstdint>

namespace pes::run_settings {

struct Numbers {
  uint32_t record = 195, team_state = 2, instruction = 29;  // OPEN: their names
};

}  // namespace pes::run_settings
