// The numbers of "should he hold the action back" (0x14062AF10); PES's values.
#pragma once

namespace pes::hold_back {

struct Numbers {
  float facing_within_deg = 65.0f;  // the man on the ball and he look nearly the same way
  float turned_from_him_over = 75.0f;
  float same_way_deg = 45.0f;
  float catch_up_share = 0.3f;  // of a second of ticks
  int running_action = 5, guarding_action = 52;  // OPEN: their names
  int men = 11;
};

}  // namespace pes::hold_back
