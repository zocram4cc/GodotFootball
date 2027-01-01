#pragma once

#include <cstdint>

namespace pes::pass_start {

struct Numbers {
  float owner_delay_more = 1.f;                      // added to the first delay handed in, by the man with the ball
  float owner_wait = 2.f, owner_wait_flagged = 5.f;  // the second, by him (team's +0x255 set: the larger)
  float next_wait_more = 2.f;                        // added to it for the man about to get the ball
  float mate_ball_delay_more = 1.f, mate_ball_wait_more = 1.5f;
  uint32_t sixth = 6;                                // of a second: how far ahead of him the ball is taken
  float moving_mps = 0.69444442f;                    // m/s: from which a run has a velocity
  float still_squared = 1.1920929e-07f;
  float ahead_s = 0.25f;                             // s of running, kept as a distance
};

}  // namespace pes::pass_start
