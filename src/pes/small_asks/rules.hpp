// The rules inside the five short questions.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::small_asks {

// His bit in a team's mask; a number that is no player's counts as the first man.
inline bool InMask(int32_t mask, uint32_t man) {
  return (mask >> (man < uint32_t(kNumbers.players) ? man % kNumbers.team : 0)) & 1;
}
// The value read by 0x140A48910 at +1 that 0x140611BD0 looks further into.
inline bool LooksFurther(int8_t state) { return uint32_t(state - 2) <= 1; }
// The row of a player in a side-sorted list.
inline int Row(int in_side, int man) { return in_side + (man >= kNumbers.team ? kNumbers.team : 0); }

}  // namespace pes::small_asks
