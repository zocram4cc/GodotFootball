// The numbers of when a man's word from his side is over. Values are PES's own, as the program holds them.
#pragma once

namespace pes::word_over {

struct Numbers {
  int first_real = 2, word_47 = 47, word_34 = 34;  // words 0 and 1 are none
  int event_31 = 31;                               // the third argument with which an own question of PES ends it
  float behind_line_m = -8;                        // word 34: this far of the other side's line ends it
  float ball_near_squared = 100, ball_at_him_squared = 4;
  float lasts_s = 0.5f;                            // a word holds so long ...
  int lasts_long_s = 2;                            // ... word 34 with the ball short of his side's line, so long
};

}  // namespace pes::word_over
