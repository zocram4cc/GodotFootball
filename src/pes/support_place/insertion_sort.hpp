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
