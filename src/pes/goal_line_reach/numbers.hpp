// The numbers of the search for a ball on the goal line (0x140590C90), each PES's own.
#pragma once

namespace pes::goal_line_reach {

struct Numbers {
  float too_fast_kmh = 70.0f;     // kind 1 only: a ball faster than this is not looked at
  float reach_kind_m = 2.0f;      // how near the ball must pass him, kind 1
  float reach_other_m = 4.0f;     // and otherwise
  int ticks_other = 250;          // ticks of flight looked through; kind 1: half of 0x141E532E0
  float by_end_line_m = 0.8f;     // kind 1: no further once the ball is this near the goal line
  float on_line_m = 1.2f;         // the ball this near the goal line, along the pitch
  float turned_deg = 90.0f;       // between the two angles, unless the way is flagged
  float beside_m = 0.73f;         // nearer across than this, only 0x140591210's case takes it
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::goal_line_reach
