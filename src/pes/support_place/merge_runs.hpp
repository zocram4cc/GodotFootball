// The merge step of PES's stable sort of records of 24 bytes (0x14063BC10): take from the second run only when its record belongs before the first's.
#pragma once
#include "insertion_sort.hpp"

namespace pes::support_place {

// Leaves `a` and `b` at what was not taken; one of the runs is then at its end (or was empty from the start).
template <typename Before, typename Take>
void MergeWhileBoth(SortedRecord*& a, SortedRecord* a_end, SortedRecord*& b, SortedRecord* b_end, Before before, Take take) {
  if (a == a_end || b == b_end) return;
  for (;;) {
    if (before(*b, *a)) {
      take(*b);
      if (++b == b_end) return;
    } else {
      take(*a);
      if (++a == a_end) return;
    }
  }
}

}  // namespace pes::support_place
