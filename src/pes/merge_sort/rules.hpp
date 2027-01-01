// The order of the passes: runs of 32, then merged to the buffer and back, the width doubling at each.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::merge_sort {

template <typename Insert, typename Out, typename Back>
void Sort(uint64_t first, uint64_t last, int64_t count, Insert&& insert, Out&& out, Back&& back) {
  uint64_t at = first;
  for (int64_t runs = count >= kNumbers.run ? count >> 5 : 0; runs; --runs) {
    const uint64_t next = at + uint64_t(kNumbers.run) * kNumbers.record;
    insert(at, next);
    at = next;
  }
  insert(at, last);
  for (int64_t width = kNumbers.run; width < count; width *= 2) {
    out(width);
    width *= 2;
    back(width);
  }
}

}  // namespace pes::merge_sort
