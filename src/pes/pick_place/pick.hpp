// Which place of a side is picked (0x1405204D0)? A man in play whose record has its second byte set; else the highest value of those of the
// first group (if three are in play there), of the second, of the third; else the first place with a man in play or held back.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::pick_place {

// World: LooksUpTheSide(), IsInPlay(place), IsAway(place), Group(place), IsMarkedInRecord(place), Value(place, value&) (false: has none).
template <typename World>
int Pick(World& he, const Numbers& n = {}) {
  he.LooksUpTheSide();
  int groups[3][11];
  int counts[3] = {0, 0, 0};
  for (int place = 0; place < n.places; ++place) {
    if (!he.IsInPlay(place)) continue;
    const int role = he.Group(place);
    if (role < 1 || role > n.third_group_to) continue;
    const int g = role <= n.first_group_to ? 0 : role <= n.second_group_to ? 1 : 2;
    groups[g][counts[g]++] = place;
  }
  for (int place = 0; place < n.places; ++place)
    if (he.IsInPlay(place) && he.IsMarkedInRecord(place)) return place;

  int picked = n.nobody;
  for (int g = 0; g < 3; ++g) {
    if (counts[g] < (g == 0 ? n.least_of_the_first_group : 1)) continue;
    uint16_t best = 0;
    for (int k = 0; k < counts[g]; ++k) {
      uint16_t value = 0;
      if (!he.Value(groups[g][k], value) || best > value) continue;
      picked = groups[g][k];
      best = value;
    }
    if (picked != n.nobody) return picked;
  }
  for (int place = 0; place < n.places; ++place)
    if (he.IsInPlay(place) || he.IsAway(place)) return place;
  return picked;
}

}  // namespace pes::pick_place
