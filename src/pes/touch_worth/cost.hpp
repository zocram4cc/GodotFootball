// What does another man's touch count for (0x140A6DD30)? Nothing without one, less than nothing from his own side; from the other side a
// little, more if the noted vector is not nothing and the touch is of a kind that counts. OPEN: what the caller does with it.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::touch_worth {

// World: Other(), IsMarked(), ClipMotion(), MotionBits(motion), ClipBits(), VectorSquared().
template <typename World>
float Worth(World& he, int man, const Numbers& n = {}) {
  const int other = he.Other();
  if (static_cast<unsigned>(other) > 21) return 0.0f;
  if ((man >= 11 && man < 22) == (other >= 11 && other < 22)) return n.own_side;
  if (he.IsMarked()) return 0.0f;
  const int motion = he.ClipMotion();
  const bool by_table = motion < n.motions_in_table && (he.MotionBits(motion) & n.table_bits) != 0;
  if (!by_table && (he.ClipBits() & n.clip_bit) == 0) return n.still;
  return he.VectorSquared() <= n.at_rest ? n.still : n.moving;
}

}  // namespace pes::touch_worth
