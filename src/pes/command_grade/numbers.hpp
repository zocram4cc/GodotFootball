// The numbers of 0x1409F8870. The kinds of command are PES's own numbers.
#pragma once

#include <cstdint>

namespace pes::command_grade {

struct Numbers {
  uint8_t commands_below = 248, command_mask = 127;
  int command_asks_again = 15, command_by_the_caller = 70;
  int sort_2 = 2, sort_3 = 3, sort_4 = 4, sort_11 = 11, sort_13 = 13;  // what 140A65B80 puts at +8 (OPEN)
  uint32_t event_first = 6, event_second = 7;
  int without_command = 2, own_event = 4, own_event_kind = 3;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::command_grade
