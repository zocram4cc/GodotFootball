// The numbers of "who may go at their man on the ball" (0x1406324A0); PES's values.
#pragma once
#include <cstdint>

namespace pes::challenger {

struct Numbers {
  uint32_t nobody = 255;
  float high_ball_m = 1.5f;
  int asked_55d40 = 2;                       // OPEN
  int holder_motion_wide = 10;               // OPEN: a clip's motion
  float figure_under = 3.0f, figure_under_wide = 5.0f;
  int not_in_motion[5] = {17, 20, 80, 82, 87};  // motions of his that keep him out; OPEN: their names
};

}  // namespace pes::challenger
