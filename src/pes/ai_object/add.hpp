// 0x140924300: base plus bonus, six values of a byte each, none past 255. INF: a man's six ability values and what raises them.
#pragma once
#include <cstdint>

namespace pes::ai_object {

inline void AddCapped(const uint8_t (&base)[6], const uint8_t (&bonus)[6], uint8_t (&sum)[6]) {
  for (int i = 0; i < 6; ++i) {
    const int v = base[i] + bonus[i];
    sum[i] = uint8_t(v < 255 ? v : 255);
  }
}

}  // namespace pes::ai_object
