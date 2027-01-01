#pragma once

#include <cstdint>

namespace pes::ball_to_come {

struct Numbers {
  uint32_t last_player = 21;
  uint32_t state_divisor = 10;                    // the holder's state has to have more than a tenth of a second left (in ticks)
  int long_kind = 9;                              // of the holder's state: which, OPEN
  float short_way = 10.f, long_way = 30.f;        // metres ahead of the ball
  int first_kind = 1, last_kind = 3, other_kind = 16;  // kinds of the last thing done that may still be under way: which, OPEN
  int fresh_frames = 5;                           // of the match: so long the ball's own forecast counts
};

}  // namespace pes::ball_to_come
