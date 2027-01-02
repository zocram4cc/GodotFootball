#pragma once

#include <cstdint>

namespace pes::cut_it_out {

struct Numbers {
  uint32_t excluded_word = 32;        // of the team's word for him (+0xB748) (OPEN)
  int scene_kinds[4] = {1, 2, 3, 16};  // the scenes in which it is asked (OPEN their names)
  int aiming = 5;                     // of the taker's motion +0x5D0: he has an aim of his own (INF)
  float past_m = 1.2f;                // m: the ball's way is taken this far past its aim
  float start_s = 0.2f;               // s: sooner than this nobody can
  uint32_t never = 250;               // frames: nor later than this
  float head_high_m = 2.2f;           // m: the ball above this is out of reach
  float reach_squared = 64.f;         // m^2: 8 m from the crossing when he gets there
  float grace_s = 0.5f;               // s he may be later than the ball
};

}  // namespace pes::cut_it_out
