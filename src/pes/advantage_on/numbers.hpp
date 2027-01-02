#pragma once

#include <cstdint>

namespace pes::advantage_on {

struct Numbers {
  uint32_t third = 3;            // of the count 0x14050CD70 gives: as much as the judge waits
  int kind_card = 2;             // the judge's kind (+0x28) for which a card of three is looked at (OPEN)
  int card = 3;                  // of what 0x140A73E20 gives (OPEN)
  int restart_kinds[4] = {7, 11, 12, 13};  // scenes in which it is weighed at once
  int taken_kinds[5] = {1, 2, 3, 4, 6};    // scenes in which only the other side's restart is weighed
  int down = 17;                 // the man's action: he is on the ground (INF)
  float at_the_ball_m = 3.f;     // m: the restart's spot this near the ball: both are measured to the ball
};

}  // namespace pes::advantage_on
