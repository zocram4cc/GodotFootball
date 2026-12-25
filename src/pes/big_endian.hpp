// CRI's files (cue sheets, HCA waves) write their numbers with the high byte first.
#pragma once

#include <cstdint>

namespace pes {

inline uint32_t Be(const uint8_t* p, int bytes) {
  uint32_t v = 0;
  for (int i = 0; i < bytes; ++i) v = v << 8 | p[i];
  return v;
}

}  // namespace pes
