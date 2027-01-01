// Who of a side takes it (0x140522300): his number in the team, 255 for nobody. The team's word puts the men into four
// groups; the first group with anyone who may take it decides, by the lowest score.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::who_takes_it {

inline constexpr uint32_t kNobody = 255, kTeam = 11;

struct Group {
  uint32_t count = 0, man[kTeam] = {};
};

// `He` answers about the side and its men (pes_adapter.cpp).
template <class He>
uint32_t Taker(He& he, const Numbers& n) {
  he.LookAtTheSide();
  const uint32_t words[4] = {n.by_order[0], n.by_order[1], n.by_skill[0], n.by_skill[1]};
  Group group[4];
  for (uint32_t number = 0; number < kTeam; ++number) {
    if (!he.IsPlaying(number)) continue;
    const uint32_t word = he.TeamsWord(number);
    for (int g = 0; g < 4; ++g)
      if (word == words[g]) group[g].man[group[g].count++] = number;
  }
  uint32_t best = kNobody;
  for (int g = 0; g < 4; ++g) {
    uint8_t lowest = n.worst;
    for (uint32_t i = 0; i < group[g].count; ++i) {
      const uint32_t number = group[g].man[i];
      if (!he.MayTakeIt(number)) continue;
      const uint8_t score = g < 2 ? he.Rank(number, n.rank_kind) : he.SkillScore(number, n);
      if (score >= lowest) continue;
      best = number;
      lowest = score;
    }
    if (best != kNobody) break;
  }
  return best;
}

}  // namespace pes::who_takes_it
