// The values 0x140A3A690 tests. OPEN: what the states, modes and sorts of restart name.
#pragma once

#include <cstdint>

namespace pes::restart_asks {

struct Numbers {
  int never_state = 90, waiting_state = 92;  // byte +1 of 0x140A48910's record
};

}  // namespace pes::restart_asks
