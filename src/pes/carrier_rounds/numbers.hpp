#pragma once

#include <cstdint>

namespace pes::carrier_rounds {

struct Numbers {
  // --- the round of the thoughts
  int thoughts = 25;             // kinds of thought
  int every_frame = 3, sometimes = 4;  // bits of the due flags: which, OPEN

  // --- a through ball or else in his mind: may he hurry (degrees his carry turns)
  float level_zero_turn = 30.f;
  float level_three_turn = 90.f, level_three_turn_unflagged = 120.f;
  float level_four_turn_one = 120.f, level_four_turn_two = 90.f;
  uint32_t level_four_twice = 2;
  float other_turn_first = 120.f, other_turn = 30.f, other_turn_unflagged = 60.f;
  float facing_turn = 30.f;
};

}  // namespace pes::carrier_rounds
