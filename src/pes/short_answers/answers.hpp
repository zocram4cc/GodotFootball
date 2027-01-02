// Two rules among five short functions; the other three only pass the question on.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::short_answers {

// 0x14050CD70: 0.8 s in ticks, which pending_foul holds a foul for.
inline uint64_t HoldTicks(float ticks_per_s) { return uint64_t(int64_t(ticks_per_s * kNumbers.hold_s + kNumbers.rounding)); }

// 0x140520DE0, without its first question: 1, 2 or 3 by the object's setting.
inline uint32_t BySetting(uint8_t setting) {
  if (setting == 0) return kNumbers.one;
  return setting < 2 ? kNumbers.two : kNumbers.three;
}

}  // namespace pes::short_answers
