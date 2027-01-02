#pragma once

#include <cstdint>

namespace pes::motion_touch {

struct Numbers {
  int32_t dives = 3650, other_built_in = 3964;  // two motions whose marks are in the program, not in the motion's own record
  uint32_t dive_marks = 34, other_marks = 24;   // how many each has
  uint32_t own_records = 4389;                  // motions below this have a record of their own; the rest share one
  uint64_t record_bytes = 912;
  float recorded_rate = 60.f;                   // frames a second the marks were recorded at
};

}  // namespace pes::motion_touch
