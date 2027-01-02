// The one rule of 0x140928FC0 that is its own: where in his motion a man is, for the byte at his mind's +0xC76C (0 none, 1 late, 2 early).
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_thinks {

// Once early, he stays early.
inline uint8_t Timing(uint8_t now, uint16_t frame, uint16_t touch) {
  if (now == 2 || !(frame < touch)) return 2;
  return int(frame) > int(touch) * kNumbers.late_percent / 100 ? 1 : 2;
}

}  // namespace pes::man_thinks
