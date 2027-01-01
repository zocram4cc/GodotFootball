// Reading and clearing fields of small objects (OPEN what they are), and the man who played after an event of kind 5.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::small_fields {

// 0x140511020: looks back up to five events for kind 5 and, before it in the list, one of 1, 2, 3 or 16 with the same word at +4.
template <class Events>
uint32_t ManAfterKindFive(Events& events) {
  for (int k = 0; k < kNumbers.looked_back; ++k) {
    if (events.Look(k) != kNumbers.opened_by) continue;
    const int next = events.LookAtTheNext(k + 1);
    if (!(uint32_t(next - 1) <= 2 || next == 16)) continue;
    if (events.SameWord()) return events.ManOfTheNext();
  }
  return kNumbers.no_man;
}

}  // namespace pes::small_fields
