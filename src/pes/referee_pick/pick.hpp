// 0x1405B6490: of each side in turn, the first man of up to three lists (bits by man) who passes a test. The other side can take it over, but
// only from its first list that PES reads.
#pragma once
#include <cstdint>

namespace pes::referee_pick {

inline constexpr uint32_t kNobody = 255, kTeamSize = 11;
inline constexpr int kLists = 3;

// `Match`: Enabled(side), Allows() -> whether the object at Main+0x400 lets the search go on, List(side, n), Passes(man).
template <class Match>
uint32_t Pick(Match& match) {
  uint32_t found = kNobody;
  bool on = true;  // once off it stays off for the other side too
  for (int side = 0; side < 2; ++side) {
    on = match.Enabled(side) && on;
    if (!match.Allows()) {
      on = false;
      continue;
    }
    if (!on) continue;
    for (int n = 0; n < kLists; ++n) {
      if (match.List(side, n) != 0) {
        for (uint32_t man = uint32_t(side) * kTeamSize; man < uint32_t(side + 1) * kTeamSize; ++man) {
          // PES reads the list again for every man, after whatever the test of the last one did.
          if ((match.List(side, n) >> (man & 31) & 1) && match.Passes(man)) {
            found = man;
            break;
          }
        }
      }
      if (found < 2 * kTeamSize) break;
    }
  }
  return found;
}

}  // namespace pes::referee_pick
