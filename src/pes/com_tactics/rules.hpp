// The rules of 0x1406006D0, each named after what it tests.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::com_tactics {

// The new value of the team's tactics level after a change, or `level_now` unchanged.
inline int LevelAfter(int choice, int team_word, int level_now) {
  const Numbers& n = kNumbers;
  if (team_word >= n.keen_level && uint32_t(choice - n.attacking_from) < uint32_t(n.attacking))
    return team_word >= n.keenest_level ? n.keenest_level : n.keen_level;
  if (team_word <= n.shy_level && uint32_t(choice - n.defending_from) < uint32_t(n.defending))
    return team_word <= n.shyest_level ? n.shyest_level : n.shy_level;
  return level_now;
}

inline bool WantsTheNinth(float at_least, float at_most) { return !(kNumbers.ninth_least > at_least) && !(at_most > kNumbers.ninth_most); }

}  // namespace pes::com_tactics
