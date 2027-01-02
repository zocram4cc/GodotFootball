// The numbers of 0x1409F2990.
#pragma once

namespace pes::aim_point {

struct Numbers {
  float short_m = 5.0f, step_m = 10.0f, long_m = 20.0f;
  float turn_share = 0.800000011920929f;   // of the angle between the bearing to the ball and to the other man
  float widest_deg = 125.0f;               // off the middle line at most
  float pace = 22.5f;                      // handed to 0x14043C430
  float piece = 0.6944444179534912f;       // over the frames of a second, to 0x140A6C6D0
  float pieces = 6.0f;
  int match_byte_high = 20;                // the match's +0x11B0 over this
};

}  // namespace pes::aim_point
