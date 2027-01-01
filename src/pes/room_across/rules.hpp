// From 0 (an opponent 5.5 m or nearer across) to 1 (9 m or more).
#pragma once
#include "numbers.hpp"

namespace pes::room_across {

inline float Room(float across) {
  if (kNumbers.none_across_m >= across) return 0.0f;  // an unordered number goes on, as in PES
  return across >= kNumbers.all_across_m ? 1.0f : (across - kNumbers.none_across_m) / (kNumbers.all_across_m - kNumbers.none_across_m);
}

}  // namespace pes::room_across
