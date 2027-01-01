// 0x140A79240: sort by halves, through the spare room when a half fits into it, and merge.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::stable_sort {

// `Steps` does one step on entries [from, to), counted from the first.
template <class Steps>
void Sort(Steps& steps, int64_t count) {
  if (count <= kByInsertion) return steps.ByInsertion();
  const int64_t half = (count + 1) / 2;
  if (half <= steps.Room()) {
    steps.ThroughTheRoom(0, half);
    steps.ThroughTheRoom(half, count - half);
  } else {
    steps.ByHalves(0, half);
    steps.ByHalves(half, count - half);
  }
  steps.Merge(half, count - half);
}

}  // namespace pes::stable_sort
