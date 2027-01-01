// Is a man at a place before the opponent nearest to it on that way (0x1405A7520)? No address of PES's here.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::first_to_place {

inline bool IsWithinHisReach(float along, float across, float off_the_attack, float squared_distance, const Numbers& n = kPes) {
  if (std::fabs(along) > n.along) return false;
  if (off_the_attack > n.off_the_attack && std::fabs(across) > n.across_then) return false;
  return !(squared_distance > n.within_squared);
}

// Of the opponents about the way to the place, the one nearest to the place; 255 if there is none.
template <class Match>
uint32_t OpponentNearestThePlaceOnHisWay(Match& match, float way_to_place, const Numbers& n = kPes) {
  constexpr uint32_t kNobody = 255, kTeamSize = 11;
  uint32_t nearest = kNobody;
  float nearest_squared = 1000000.0f;
  for (uint32_t nth = 0; nth < kTeamSize; ++nth) {
    const uint32_t opponent = match.Opponent(nth);
    if (!match.IsOnThePitch(opponent)) continue;
    if (match.OffTheWay(way_to_place, opponent) > n.opponents_cone) continue;
    const float squared = match.SquaredToThePlace(opponent);
    if (nearest_squared > squared) nearest_squared = squared, nearest = opponent;
  }
  return nearest;
}

}  // namespace pes::first_to_place
