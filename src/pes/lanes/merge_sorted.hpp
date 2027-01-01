// Two runs already in order, side by side, put into one in order, with a side buffer: the standard library's merge, as PES has it compiled.
// A run that fits the buffer is moved there and merged back; else the longer run is halved, the other cut to match, the middle parts
// swapped, and both halves merged the same way. Records are 24 bytes.
#pragma once
#include <cstdint>

namespace pes::lanes {

// W answers from PES: capacity(), in_place_pair(first, mid), buffer_front(first, mid, last), buffer_back(first, mid, last),
// lower(mid, last, value), upper(first, mid, value), rotate(first, mid, last, left, right), merge(first, mid, last, left, right).
template <typename W>
void MergeSorted(W& w, uint64_t first, uint64_t mid, uint64_t last, int64_t left, int64_t right) {
  constexpr int64_t kRecord = 24;
  if (left == 0) return;
  for (;;) {
    if (right == 0) return;
    if (left + right == 2) return w.in_place_pair(first, mid);
    if (left <= right && left <= w.capacity()) return w.buffer_front(first, mid, last);
    if (right <= w.capacity()) return w.buffer_back(first, mid, last);
    uint64_t first_cut, second_cut;
    int64_t left_part, right_part;
    if (right < left) {
      left_part = left / 2;
      first_cut = first + uint64_t(left_part * kRecord);
      second_cut = w.lower(mid, last, first_cut);
      right_part = int64_t(second_cut - mid) / kRecord;
    } else {
      right_part = right / 2;
      second_cut = mid + uint64_t(right_part * kRecord);
      first_cut = w.upper(first, mid, second_cut);
      left_part = int64_t(first_cut - first) / kRecord;
    }
    left -= left_part;
    const uint64_t new_mid = w.rotate(first_cut, mid, second_cut, left, right_part);
    w.merge(first, first_cut, new_mid, left_part, right_part);
    right -= right_part;
    first = new_mid;
    mid = second_cut;
    if (left == 0) return;
  }
}

}  // namespace pes::lanes
