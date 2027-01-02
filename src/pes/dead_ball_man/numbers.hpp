// Every number of 0x1409F4B30.
#pragma once

namespace pes::dead_ball_man {

struct Numbers {
  int open_play = 1, kind_of_restart = 4;  // the clock's +0x116C must not be the first, its +0x1554 must be the second
  int motion_kind = 54;
  float short_of_box_m = 8.f;              // his man may be this far short of the box line
  float across_from_ball_m = 17.f;         // and must be at least this far across from the place at the clock's +0x1564
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::dead_ball_man
