// The numbers of "how long ago did he last do it" (0x140A4E120); PES's values.
#pragma once

namespace pes::man_events {

struct Numbers {
  float never_s = 6000.0f, rounding = 0.5f;  // the answer when he never did, in ticks of that many seconds
  int kept = 4;                              // events kept for each man
};

}  // namespace pes::man_events
