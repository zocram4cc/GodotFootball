// 0x14063FBC0.
#include "two.hpp"

namespace pes::two_deepest {

void TwoDeepest(Match& match, int32_t side, uint32_t& first, uint32_t& second) {
  for (uint32_t number = 0; number < kTeamSize; ++number) {
    const uint32_t player = uint32_t(side) * kTeamSize + number;
    if (player >= kPlayers || !match.IsOnThePitch(player)) continue;
    match.Enter(player, match.Along(player));
  }
  match.Sort();
  bool found = false;
  for (uint32_t rank = 1; rank < kTeamSize; ++rank) {
    const uint32_t player = match.AtRank(rank);
    if (player >= kPlayers || !match.IsOnThePitch(player)) continue;
    if (found) {
      second = player;
      return;
    }
    first = player;
    found = true;
  }
}

}  // namespace pes::two_deepest
