// Whether a man cannot leave the motion he is in.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::held_by_motion {

template <typename He>
bool IsHeldByHisMotion(He& he, const Numbers& n = kPes) {
  const int kind = he.MotionKind();
  for (const int held : n.always)
    if (kind == held) return true;
  if (!he.Strikes(kind)) return false;
  const float frame = float(he.Frame());
  if (!(frame > float(he.ContactFrame()))) return false;  // the contact is still to come
  if (he.EndFrame() == 0) return false;
  const float end = float(he.EndFrame());
  return end > float(uint64_t(he.TicksPerSecondAsNumber() * n.after_contact_s + n.rounding)) + frame;
}

}  // namespace pes::held_by_motion
