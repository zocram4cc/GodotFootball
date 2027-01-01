// The tests of 0x14211FBF0 that need no memory of PES.
#pragma once

#include <cstdint>

namespace pes::kick_side {

// His heading outside what lies between the two posts
inline bool Outside(float heading, float to_one, float to_other) {
  const float low = to_one < to_other ? to_one : to_other, high = to_other > to_one ? to_other : to_one;
  return !(heading >= low) || !(high >= heading);
}

// The turn to the place is to the side `his` allows: 0 for turns above nought, 1 for below
inline bool OnHisSide(float turn, uint8_t his) { return (turn > 0.0f && his == 0) || (0.0f > turn && his == 1); }

}  // namespace pes::kick_side
