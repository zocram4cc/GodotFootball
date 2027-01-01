// Bit 30 of one of a motion's second keys; 24 motions from 2100 answer for themselves. What the bit means: OPEN. 0x1406B18C0.
#pragma once
#include <cstdint>

namespace pes::motion_mark {

inline constexpr uint32_t kFirstSpecial = 0x834, kSpecials = 25, kLookedUp = 25182209;  // of the 25: which still look it up

class Match {
 public:
  virtual uint32_t KeyWord(uint32_t motion, uint32_t key) = 0;
};

inline uint32_t Mark(Match& match, uint32_t motion, uint32_t key) {
  const uint32_t special = motion - kFirstSpecial;
  if (special < kSpecials && !(kLookedUp >> special & 1)) return 1;
  return match.KeyWord(motion, key) >> 30 & 1;
}

}  // namespace pes::motion_mark
