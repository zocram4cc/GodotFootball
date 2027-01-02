// Is he free near the ball, so that a run of this kind can stop? He has to be close to the team's place for the ball, have no opponent
// on him, and not stand beyond a line of the field.
#pragma once

#include <cmath>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::free_near_ball {

using carrier::Vec3;

template <typename He>
bool IsHeClearThere(He& he, const Numbers& n) {
  if (he.OpponentWithin(n.opponent_room)) return false;
  return !(he.Attack() * he.Place().x > he.FieldLine() + n.past_line);
}

template <typename He>
bool IsHeFreeNearTheBall(He& he, const Numbers& n, int run) {
  if (static_cast<unsigned>(run - n.first_run) > static_cast<unsigned>(n.last_run - n.first_run)) return false;
  if (!he.BeforeTheLine(n.before_line)) return false;
  he.LookUpHim();
  const Vec3 me = he.Place(), there = he.TeamsPlace();
  const float across = me.z - there.z, along = me.x - there.x;
  if (!(n.wide > std::fabs(me.z))) {  // PES's sides for a number that is not one, here and below
    if (across * across + along * along > n.wing_reach_squared) return false;
    return IsHeClearThere(he, n);
  }
  if (std::fabs(across) > n.central_across) return false;
  if (!(std::fabs(along) > n.central_along)) return IsHeClearThere(he, n);
  return he.PlaceIsFartherUp(me.x, there.x) && IsHeClearThere(he, n);
}

}  // namespace pes::free_near_ball
