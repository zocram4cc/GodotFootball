// The numbers of 0x140A6D420. The actions are PES's own numbers; their table and flags are read from the program.
#pragma once

#include <cstdint>

namespace pes::action_here {

struct Numbers {
  int nobody = 255;
  int match_at_one = 1;                       // match +0x116C (OPEN)
  int clip_kicking_off = 6, action_4 = 4, action_6 = 6;  // OPEN which motion and actions
  int event_kind = 8;                         // of 0x140A3E190's event (OPEN)
  int clip_left_alone = 68;
  int action_9 = 9, action_for_9 = 66, actions_flagged = 94, action_plain = 55;
  uint32_t flags_that_count = 0x0610003B, flag_that_keeps = 1u << 12;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::action_here
