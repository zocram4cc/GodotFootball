// The numbers of the goalkeeper's choice of a man; PES's values.
#pragma once
#include <cstdint>

namespace pes::keeper_give {

struct Numbers {
  uint32_t nobody = 255;
  int men = 11;
  float turned_deg = 80.0f;  // a man this far off the way his side attacks is left out
  // The throw (0x14050A4A0), while the ball is in play.
  float cut_out_within_m2 = 196.0f;  // their nearest man, half a second on, this near the man's own spot
  float free_room_m2 = 64.0f;        // and that spot needs their first man this far
  // The long throw (0x140509F60).
  float no_score_yet = 1000.0f, state_adds = 8.0f;
};

// The goalkeeper playing as a field man (0x140509890).
struct FieldManNumbers {
  uint32_t freed_after_s = 3;  // (as a factor on the tick rate)
  uint32_t period_3_from = 45, late_from = 120;  // OPEN: what the clock 0x140A6BD60 counts
};

}  // namespace pes::keeper_give
