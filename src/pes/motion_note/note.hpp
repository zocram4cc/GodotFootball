// 0x1409F44B0. Free of PES's memory.
#pragma once
#include <cstdint>

namespace pes::motion_note {

// `Says`: Kind(motion) (0x140A6E450), HisMotion(), TicksSinceTouch(), Frames(), HisNext() (+0x03), TakesOver() (+0x145).
// True when the record's motion is of kind 1; then `motion` may become the man's.
template <class Says>
bool Note(Says& says, int32_t& motion) {
  if (says.Kind(motion) != 1) return false;
  const int his = says.HisMotion();
  if (uint8_t(his - 2) <= 1) {  // INF: the two kicking motions
    const uint32_t since = says.TicksSinceTouch();
    if (since < uint32_t(uint64_t(says.Frames() * 0.10000000149011612f + 0.5f))) says.Kind(says.HisNext());  // PES asks, and drops it
    if (says.TakesOver()) motion = his;
  }
  return true;
}

}  // namespace pes::motion_note
