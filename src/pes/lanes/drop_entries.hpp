// Every entry with a given number is taken out of a counted list; those behind move up.
#pragma once
#include <cstdint>

namespace pes::lanes {

struct ListEntry {
  uint32_t number;
  uint32_t a, b;  // OPEN
};

inline void DropEntries(uint32_t& count, ListEntry* entries, uint32_t number) {
  for (uint32_t i = 0; i != count;) {
    if (entries[i].number != number) {
      ++i;
      continue;
    }
    entries[i] = {0, 255, 255};  // stays when it was the last: PES leaves the old place cleared
    for (uint32_t k = i + 1; k != count; ++k) entries[k - 1] = entries[k];
    --count;
  }
}

}  // namespace pes::lanes
