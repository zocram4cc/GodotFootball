// How each man of the side with the ball stands to the other side's line, at the furthest forward of the places he is about to be
// (0x140A7B7A0).
#pragma once

#include <cstdint>

#include "../team_shape.hpp"

namespace pes::line_marks {

using shape::Vec3;

enum Mark : int { kPastFar = 0, kPastNear = 1, kPastAtLine = 2, kLevel = 3, kNone = -1 };

class Man {
 public:
  // The k-th of the places asked about (0..9). True if it is further forward than `best`, which then becomes it.
  virtual bool Further(int k, Vec3& best, int8_t forward) = 0;
 protected:
  ~Man() = default;
};

// `out` gets the place the mark was judged at.
Mark Judge(Man& man, int8_t forward, float line, const Vec3& now, Vec3& out);

}  // namespace pes::line_marks
