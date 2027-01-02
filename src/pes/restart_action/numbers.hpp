// The action and restart numbers of "which action is it really" (0x1409F5360); PES's values, names OPEN.
#pragma once
#include <cstdint>

namespace pes::restart_action {

struct Numbers {
  uint32_t set_piece_play = 2, play = 3;
  uint32_t last_restart = 5;               // the restart kind of the last case
  uint32_t plain_clip_kind = 0x23000000u;  // the top byte of a clip's first word
};

}  // namespace pes::restart_action
