// 0x140521E40. Places are 0..10 of a side's team sheet; kNobody when no man may go.
#pragma once
#include <cstdint>

namespace pes::go_off {

inline constexpr int kNobody = 255, kSideSize = 11;
inline constexpr int kFirstRole = 8, kSecondRole = 7, kLastRole = 9;  // PES's numbers of positions
inline constexpr int kWorthLimit = 100;                              // a man worth this or more never goes

// `Coach`: IsOn(place), Role(place), Skips(place) (0x1410A3660), MayBeTaken(place) (0x140A3AC20), IsKept(place) (0x140A3F390),
// Worth(place), TiredWorth(place).
template <class Coach>
int Pick(Coach& coach) {
  int places[3][kSideSize], count[3] = {0, 0, 0};
  for (int place = 0; place < kSideSize; ++place) {
    if (!coach.IsOn(place)) continue;
    const int role = coach.Role(place);
    const int list = role == kSecondRole ? 1 : role == kFirstRole ? 0 : role == kLastRole ? 2 : -1;
    if (list >= 0) places[list][count[list]++] = place;
  }
  // One man up the pitch, or none, stays whatever he is worth.
  if (count[0] + count[1] + count[2] <= 1) return kNobody;
  for (int list = 0; list < 3; ++list) {
    int chosen = kNobody, least = kWorthLimit;
    for (int k = 0; k < count[list]; ++k) {
      const int place = places[list][k];
      if (list == 0) {
        if (coach.Skips(place) || coach.IsKept(place)) continue;
      } else if (!coach.MayBeTaken(place) || coach.IsKept(place)) {
        continue;
      }
      const int worth = list == 2 ? coach.TiredWorth(place) : coach.Worth(place);
      if (least > worth) {
        least = worth;
        chosen = place;
      }
    }
    if (chosen != kNobody) return chosen;
  }
  return kNobody;
}

}  // namespace pes::go_off
