// The numbers of a man's level at once after a ball struck hard. Values are PES's own, as the program holds them.
#pragma once
#include <cstdint>

namespace pes::reaction {

struct Numbers {
  int move_4 = 4, becomes = 3;
  uint32_t event_within_percent = 50;  // of a second
  float ball_fast_squared = 69.4444580078125f;
  float already_heading_deg = 45;
};

}  // namespace pes::reaction
