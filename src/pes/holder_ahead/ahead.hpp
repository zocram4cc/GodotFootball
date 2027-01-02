// Is their man on the ball facing our heading, no wider than the box (0x140611AE0)? Only while their team is in state 3.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::holder_ahead {

// World: TheirTeamState(), Holder(), TurnedFromOurHeading(man), Z(man), BoxHalfWidth().
template <typename World>
bool TheirHolderComesThrough(World& he, const Numbers& n = {}) {
  if (he.TheirTeamState() != n.state_of_their_team) return false;
  const uint32_t holder = he.Holder();
  if (holder > 21) return false;
  if (he.TurnedFromOurHeading(holder) > n.facing_within_deg) return false;
  const float z = std::fabs(he.Z(holder));
  return !(z > he.BoxHalfWidth());
}

}  // namespace pes::holder_ahead
