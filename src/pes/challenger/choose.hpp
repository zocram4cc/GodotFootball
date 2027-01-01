// Who of the side may go at their man on the ball (0x1406324A0)? The first of the side in the holder's list who is not the man 0x140A62960
// names, if the ball is low (or the team notes no man), nothing holds him back and he is near. 255 for nobody.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::challenger {

// World: see pes_adapter.cpp.
template <typename World>
uint32_t Choose(World& he, const Numbers& n = {}) {
  const uint32_t holder = he.HolderOrTheirManOfNote();
  if (holder > 21) return n.nobody;
  bool up = false;
  if (!(he.BallUnknown04() <= 0.0f)) {
    up = !(he.BallUnknown04() <= n.high_ball_m);
  } else {
    up = he.BallHeightNow() > n.high_ball_m;
  }
  if ((he.BallUnknown18() > n.high_ball_m || up) && he.NotedMan() <= 21) return n.nobody;
  const uint32_t named = he.NamedMan();
  const uint32_t man = he.FirstNearHolder(holder, named);
  const int holder_motion = he.HoldersMotion(holder);
  if (man > 21 || named == man) return n.nobody;
  if (he.SideIsAsked(n.asked_55d40)) return n.nobody;
  const int place = int(man % 11);
  if (he.PlaceIsShut(place)) return n.nobody;
  if (!he.PlaceHasAWord(place) && holder_motion != n.holder_motion_wide) return n.nobody;
  const int motion = he.HisMotion(man);
  const float figure = he.FigureToTheBall(man);
  for (const int keeps_out : n.not_in_motion)
    if (motion == keeps_out) return n.nobody;
  const float under = holder_motion == n.holder_motion_wide ? n.figure_under_wide : n.figure_under;
  return under > figure ? man : n.nobody;
}

}  // namespace pes::challenger
