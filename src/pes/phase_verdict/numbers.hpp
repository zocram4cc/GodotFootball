// The numbers of the verdict 0x1405BB1E0; PES's values, names OPEN.
#pragma once
#include <cstdint>

namespace pes::phase_verdict {

struct Numbers {
  uint32_t event_asked = 36, event_none = 55;
  uint32_t event_type_seconds_34 = 1, event_type_seconds_14 = 4;  // which time of the settings an event holds for
  float round = 0.5f;
  int men = 11, behind_at_least = 2;
  int action_17 = 17, asked_4 = 4;
};

}  // namespace pes::phase_verdict
