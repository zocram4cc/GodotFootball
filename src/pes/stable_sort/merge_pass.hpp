// 0x14063BAD0: one pass of the merge sort over entries of 24 bytes: neighbouring runs of `chunk` are merged into the other buffer.
#pragma once
#include <cstdint>

namespace pes::stable_sort {

// `Steps`: Merge(from, middle, to) and CopyRest(from), all counted in entries; each appends to the other buffer.
template <class Steps>
void MergePass(Steps& steps, int64_t count, int64_t chunk) {
  int64_t from = 0, left = count;
  for (; left >= 2 * chunk; left -= 2 * chunk, from += 2 * chunk) steps.Merge(from, from + chunk, from + 2 * chunk);
  if (left > chunk)
    steps.Merge(from, from + chunk, count);
  else
    steps.CopyRest(from);
}

}  // namespace pes::stable_sort
