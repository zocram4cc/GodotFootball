// Which defender to give up (0x140523210 asks; INF: for a change): of the full backs on the pitch who may be taken, the one 0x140520E50 rates lowest (under
// 100, the first of equals); with no such full back, the same among the centre backs. 255: none.
#pragma once
#include <cstdint>

#include "../role.hpp"

namespace pes::support_place {

inline constexpr int kNoDefender = 255;

// `role(place)` is read for the eleven places; `may(place)` and `rating(place)` are asked only for the role in turn.
template <typename OnPitch, typename RoleAt, typename May, typename Rating>
int DefenderToGiveUp(OnPitch on_pitch, RoleAt role, May may, Rating rating) {
  int backs[2][11], count[2] = {0, 0};  // full backs, centre backs
  for (int place = 0; place < 11; ++place) {
    if (!on_pitch(place)) continue;
    const Role r = role(place);
    const int list = r == Role::kFullBack ? 0 : r == Role::kCentreBack ? 1 : -1;
    if (list >= 0) backs[list][count[list]++] = place;
  }
  for (int list = 0; list < 2; ++list) {
    int chosen = kNoDefender;
    uint8_t lowest = 100;
    for (int k = 0; k < count[list]; ++k) {
      const int place = backs[list][k];
      if (!may(place)) continue;
      const uint8_t value = rating(place);
      if (value < lowest) chosen = place, lowest = value;
    }
    if (chosen != kNoDefender) return chosen;
  }
  return kNoDefender;
}

}  // namespace pes::support_place
