// A share between 0 and 1 that follows a value from one mark to another, as PES reckons it: divided once, so that both ends are exact.
#pragma once

namespace pes {

// 0 up to `from`, 1 from `to` on.
inline float Rise(float x, float from, float to) {
  if (x <= from) return 0;
  return x >= to ? 1 : (x - from) / (to - from);
}

// 1 up to `from`, 0 from `to` on.
inline float Fall(float x, float from, float to) {
  if (x <= from) return 1;
  return x >= to ? 0 : (x - to) / (from - to);
}

}  // namespace pes
