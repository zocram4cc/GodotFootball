// The numbers of the amount 0x1405BBAB0 gives. PES's own values.
#pragma once

namespace pes::reach_time {

struct Numbers {
  float unknown = 33.75f;      // what is answered with nothing to go by (OPEN unit)
  int motion_kind = 4;         // 0x140A75BE0 of a fast man (OPEN)
  float fast_kmh = 12.9f;
  float fast = 45, set_piece = 70;  // times the caller's +0x20 (OPEN)
};

}  // namespace pes::reach_time
