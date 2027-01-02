// PES 0x140A79050: the insertion sort of its lists of {man, distance}, nearest first; equal distances keep their order.
#pragma once
#include <algorithm>

#include "../defence_memory.hpp"

namespace pes::sort_by_distance {

using defence::Nearest;

inline void Sort(Nearest* first, Nearest* last) {
  if (first == last) return;
  for (Nearest* next = first + 1; next != last; ++next) {
    const Nearest entry = *next;
    if (first->distance_squared > entry.distance_squared) {
      std::copy_backward(first, next, next + 1);
      *first = entry;
      continue;
    }
    Nearest* place = next;
    for (; (place - 1)->distance_squared > entry.distance_squared; --place) *place = *(place - 1);
    *place = entry;
  }
}

}  // namespace pes::sort_by_distance
