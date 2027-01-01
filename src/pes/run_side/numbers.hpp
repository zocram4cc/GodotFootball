// The numbers of which of two places a man's run leans to. Values are PES's own, as the program holds them.
#pragma once

namespace pes::run_side {

struct Numbers {
  int word_first = 29, word_last = 31;  // of his side's word for him
  float ball_flank_m = 0.2f;            // handed to 0x140A4C9A0
  float ahead_s = 0.2f;                 // he is taken where he will be so soon
  float onward_deg = 70;                // the place he makes for within this of the way of the attack ...
  float line_m = -0.2f;                 // ... and he short of the line by this: then the places are compared by direction
};

}  // namespace pes::run_side
