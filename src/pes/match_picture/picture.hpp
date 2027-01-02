// A picture of the match, taken into an object of the caller's: the ball, and each of the 22 who is on the pitch.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::match_picture {

template <typename He>
void TakeThePicture(He& he) {
  constexpr uint32_t kTeams = 2, kTeamSize = 11;
  he.TakeTheBall();
  for (uint32_t team = 0; team < kTeams; ++team) {
    he.LookAtTheTeam(team);
    for (uint32_t nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t player = team * kTeamSize + nth;
      he.Find(player);
      if (he.IsOnThePitch(player))
        he.TakeTheMan(player, team, nth);
      else
        he.TakeNobody(player);
    }
  }
}

}  // namespace pes::match_picture
