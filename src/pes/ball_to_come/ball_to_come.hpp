// Where is the ball about to be played? With a holder in the middle of a kick-like state: 10 or 30 m from the ball along his aim.
// Just after a pass-like deed: where the ball itself goes. Else: a place the team keeps.
#pragma once

#include <cstdlib>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::ball_to_come {

using carrier::Vec3;

template <typename He>
Vec3 WhereTheBallIsToCome(He& he, const Numbers& n) {
  uint32_t holder = he.Holder();
  if (holder > n.last_player) holder = he.TeamsHolder();
  if (holder <= n.last_player) {
    const int kind = he.StateKind(holder);
    if (he.IsAKickingKind(kind) && he.StateLeft() > he.TicksPerSecond() / n.state_divisor)
      return he.AheadOfTheBall(kind == n.long_kind ? n.long_way : n.short_way);
  }
  he.LookUpTheLastDeed();
  const int deed = he.DeedKind();
  if ((deed >= n.first_kind && deed <= n.last_kind) || deed == n.other_kind)
    if (!(he.FramesSinceTheDeed() > n.fresh_frames)) return he.WhereTheBallGoes();
  return he.TheTeamsPlace();
}

}  // namespace pes::ball_to_come
