// Every number of one man's think (0x140928FC0).
#pragma once

namespace pes::man_thinks {

struct Numbers {
  int record_code = 15;          // a record of this code whose byte +8 is nobody...
  int nobody = 255;
  int late_percent = 35;         // ...and the part of the motion to its touch after which he counts as late
  int places = 24;               // of the table at main + 0x180
  int open_play = 1, set_phase = 2;
  float low_m = 0.2f;            // of his body's +0xC8: below this 0x1408BFA40 is told
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::man_thinks
