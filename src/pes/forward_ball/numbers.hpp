// The numbers of "is a ball on its way forward through the middle" (0x1405A4B90); PES's values.
#pragma once
#include <cstdint>

namespace pes::forward_ball {

struct Numbers {
  uint32_t their_state_least = 3;  // and 4; OPEN: what a team's +0xA50C counts
  float inside_box_line_m = 5.0f;
  int kick_event = 1;              // what the match's event record says of a ball that counts
  uint32_t recent_rates = 2;       // seconds
  float at_least_m2 = 49.0f, within_deg = 50.0f;
  int clip_motion = 9, answer_3 = 3;  // OPEN
};

}  // namespace pes::forward_ball
