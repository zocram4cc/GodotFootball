// PES's insertion sort of records of 24 bytes (0x14063C250's short case): stable, by a comparison handed to it.
#pragma once

namespace pes::support_place {

struct SortedRecord {
  unsigned char bytes[24];
};

// `before(a, b)`: does a belong before b. `held` is where the one being placed lies while it is compared. `to_front(cur)` moves [first, cur) up by one.
template <typename Before, typename ToFront>
void InsertionSort(SortedRecord* first, SortedRecord* last, SortedRecord& held, Before before, ToFront to_front) {
  if (first == last) return;
  for (SortedRecord* cur = first + 1; cur != last; ++cur) {
    held = *cur;
    if (before(held, *first)) {
      to_front(cur);
      *first = held;
      continue;
    }
    SortedRecord* hole = cur;
    for (SortedRecord* previous = cur - 1; before(held, *previous); --previous) {
      *hole = *previous;
      hole = previous;
    }
    *hole = held;
  }
}

}  // namespace pes::support_place

namespace pes::support_place {

// The first record of a sorted run that `value` belongs before (0x14063B5D0 asks, of the same sort).
template <typename Before>
SortedRecord* FirstAfter(SortedRecord* first, SortedRecord* last, Before value_is_before) {
  for (auto count = last - first; count > 0;) {
    const auto half = count / 2;
    if (value_is_before(first[half]))
      count = half;
    else
      first += half + 1, count -= half + 1;
  }
  return first;
}

}  // namespace pes::support_place
