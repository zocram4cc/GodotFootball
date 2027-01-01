// The numbers of the gate of a man's brain. PES's own values. Metres.
#pragma once

namespace pes::brain_gate {

struct Numbers {
  float slow_ball_margin = 2, slow = 1;  // 0x140A57800's +4 up to `slow`: the goalkeeper's strip is the narrower by the margin (OPEN)
};

}  // namespace pes::brain_gate
