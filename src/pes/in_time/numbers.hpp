// The numbers of whether one is there in time for another. Values are PES's own, as the program holds them. All in seconds.
#pragma once

namespace pes::in_time {

struct Numbers {
  float most_behind_s = 0.625f;   // the third count is never taken farther behind than this
  float spare_first_s = 0.0625f;  // what has to be spared, in the first kind ...
  float spare_second_s = 0.0833f, even_second_s = 0.1f;  // ... in the second, and what counts as even there
  float spare_third_s = 0.1042f;
  int first_parts = 5, second_parts = 4;  // of the third count, how much of it is held against him
};

}  // namespace pes::in_time
