// Is their man on the way of the ball from a to b (0x142120BD0)? Asked only while the man faces it and the way is 10 m or more: their man of
// 0x140A62690, far enough from the start, and by PES's figure for him either in the cone of the way or not asked about at all.
#pragma once

#include "numbers.hpp"

namespace pes::way_watched {

// World: see pes_adapter.cpp. WayLength() is the asker's record's figure for the way.
template <typename World>
bool IsWatched(World& he, const Numbers& n = {}) {
  const float way = he.WayDeg();
  if (!(he.FacingOffDeg(way) <= n.facing_within_deg)) return false;
  if (he.RecordCount() > n.record_count_at_most) return false;
  if (n.least_length_m > he.WayLength()) return false;
  if (!he.TheirSideMayBeAsked(n.listed_at_least)) return false;
  const int man = he.TheirMan();
  if (static_cast<unsigned>(man) > 21) return false;
  if (n.man_at_least > he.FromTheStartTo(man)) return false;
  const float figure = he.Figure(man);
  if (!(figure <= n.figure_near)) {
    const float half = he.WayLength() * n.near_share;
    if (!(figure <= half * half)) return true;
  }
  return he.IsInTheCone(man, way, n.facing_within_deg, he.WayLength() / n.reach_of);
}

}  // namespace pes::way_watched
