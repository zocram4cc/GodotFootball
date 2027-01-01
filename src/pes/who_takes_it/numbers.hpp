#pragma once

#include <cstdint>

namespace pes::who_takes_it {

struct Numbers {
  // the team's word for a man (+0x4C00), in the order the groups are asked: as 6, 4, 5, 3
  uint32_t by_order[2] = {6, 4};   // these two are ranked by 0x140520E50
  uint32_t by_skill[2] = {5, 3};   // these two by what 0x141B59E20 and 0x1408C7580 give, by his 0x140A58550
  int rank_kind = 13;              // what 0x140520E50 is asked (OPEN)
  uint8_t worst = 100;             // only a score below this is taken; the lowest wins
  float base = 0.7f, share = 0.3f; // of the score, and the part his percentage adds
};

}  // namespace pes::who_takes_it
