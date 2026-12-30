#pragma once

// ucrtbase's qsort, which PES imports (0x1425306F8): a quicksort around the middle of three, short stretches by choosing the greatest. It keeps no order
// among equal entries, so where PES sorts, only these steps give its order.
#include <cstdint>

namespace ucrt {

// Sorts the entries 0 to count - 1. compare(a, b): below, at or above 0; swap(a, b) exchanges the two entries.
template <class Compare, class Swap>
void Qsort(int64_t count, const Compare& compare, const Swap& swap) {
  const auto exchange = [&](int64_t a, int64_t b) {
    if (a != b) swap(a, b);
  };
  const auto sort = [&](const auto& self, int64_t lo, int64_t hi) -> void {  // the first and the last entry
    constexpr int64_t kShort = 8;
    const int64_t length = hi - lo + 1;
    if (length <= kShort) {
      for (; hi > lo; --hi) {
        int64_t greatest = lo;
        for (int64_t p = lo + 1; p <= hi; ++p)
          if (compare(p, greatest) > 0) greatest = p;
        exchange(greatest, hi);
      }
      return;
    }
    int64_t mid = lo + length / 2;
    if (compare(lo, mid) > 0) exchange(lo, mid);
    if (compare(lo, hi) > 0) exchange(lo, hi);
    if (compare(mid, hi) > 0) exchange(mid, hi);
    int64_t low = lo, high = hi;
    for (;;) {
      if (mid > low) do ++low; while (low < mid && compare(low, mid) <= 0);
      if (mid <= low) do ++low; while (low <= hi && compare(low, mid) <= 0);
      do --high; while (high > mid && compare(high, mid) > 0);
      if (high < low) break;
      exchange(low, high);
      if (mid == high) mid = low;
    }
    ++high;
    if (mid < high) do --high; while (high > mid && compare(high, mid) == 0);
    if (mid >= high) do --high; while (high > lo && compare(high, mid) == 0);
    if (lo < high) self(self, lo, high);
    if (low < hi) self(self, low, hi);
  };
  if (count > 1) sort(sort, 0, count - 1);
}

}  // namespace ucrt
