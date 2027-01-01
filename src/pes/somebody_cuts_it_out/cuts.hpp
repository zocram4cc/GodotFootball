// Whether anybody else, of either side, gets to the ball before it reaches the man.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::somebody_cuts_it_out {

inline constexpr uint32_t kPlayersCount = 22, kNobody = 255;

template <typename He>
bool DoesSomebodyCutItOut(He& he, uint32_t tick, bool also_the_holder, const Numbers& n = kPes) {
  he.Look();
  if (tick - n.first_tick > n.tick_span) return false;
  he.TakeTheBallAt(tick + 1);
  const float reach = he.ReachOfTheMan(n.jump_of_the_man);
  if (he.BallHeight() >= reach) return false;  // an unordered one goes on
  he.BearingFromTheBallNow();
  const float distance = he.DistanceFromTheBallNow();
  const uint32_t left_out = also_the_holder ? kNobody : he.Holder();
  constexpr int kTeamSize = 11;
  for (int side = 0; side < 2; ++side)
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t other = he.Listed(side, nth);
      if (other >= kPlayersCount || other == he.Player() || other == left_out) continue;
      if (he.ListedDistance() > distance * distance + n.farther_squared_m2) break;
      if (!he.IsOnTheWay(other, distance)) continue;
      const float height = he.BallHeightWhenHeIsThere();  // before the reach, as PES asks
      if (!(height > he.ReachOfTheOther(n.jump_of_the_other) + n.over_reach_m)) return true;
    }
  return false;
}

}  // namespace pes::somebody_cuts_it_out
