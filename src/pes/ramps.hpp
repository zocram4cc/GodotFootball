// How PES grades one value by another: straight from nothing to all between two limits, and part of the way from one number to another.
#pragma once

namespace pes {

// 0 up to `from`, 1 from `to` on.
inline float Rise(float x, float from, float to) {
  if (x <= from) return 0;
  return x < to ? (x - from) / (to - from) : 1;
}

// 1 up to `from`, 0 from `to` on.
inline float Fall(float x, float from, float to) {
  if (x <= from) return 1;
  return x < to ? (x - to) / (from - to) : 0;
}

// PES multiplies by 100 and divides by it again, which rounds.
inline float PercentOfTheWay(float from, float to, float percent) { return from + (to - from) * percent / 100.0f; }
inline float PartOfTheWay(float from, float to, float share) { return PercentOfTheWay(from, to, share * 100.0f); }

}  // namespace pes
