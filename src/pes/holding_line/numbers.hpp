// The numbers of 0x140A513A0: how far up a team's line may be held.
#pragma once

namespace pes::holding_line {

struct Numbers {
  float lowest_start = 200.0f, highest_start = 0.0f;  // x, world frame: the search starts here whatever the side
  float half = 50.0f, whole = 100.0f;                 // how far from the highest towards the lowest, of a hundred
  float ahead_of_line_m = 7.800000190734863f;
  int counted = 1;  // the word at +0x87D0 of each man; OPEN: what it marks
};

}  // namespace pes::holding_line
