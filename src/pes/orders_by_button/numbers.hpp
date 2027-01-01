#pragma once

#include <cstdint>

namespace pes::orders_by_button {

struct Numbers {
  float lasts_s = 1.2f;  // s: after this long an order is taken back (a side with the team's +0x255 set)
  int says[4][2] = {{11, 4}, {12, 0}, {13, 1}, {14, 3}};  // what the pad shows -> the order noted
  int with_flag = 14, flag_when = 10;                     // of the fourth: one more bit when 0x140A6E6B0 says 10
};

}  // namespace pes::orders_by_button
