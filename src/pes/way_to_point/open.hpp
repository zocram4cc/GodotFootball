// 0x1405A7960: whether a man's way to a point leads forward, away from the opponent who is nearest to it.
//
// PES goes on to compare the man's own distance to the point with itself (it surely meant the opponent's), so that part always says yes.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::way_to_point {

// Seen: Man() (his place), Heading() (deg, his team's way), Bearing(from, to), Angle(a, b), NearestOpponent(point) (255 none),
// BearingTo(opponent) (deg, from him), Look(opponent).
template <class Seen, class Point>
bool LeadsClear(const Numbers& n, Seen& seen, const Point& point) {
  const auto& man = seen.Man();
  const float heading = seen.Heading();
  const float bearing = point.z != man.z || point.x != man.x ? seen.Bearing(man, point) : 0.0f;
  if (std::fabs(seen.Angle(heading, bearing)) > n.ahead_deg) return false;
  const uint32_t opponent = seen.NearestOpponent(point);
  if (opponent > 21) return false;
  if (n.opponent_behind_deg > std::fabs(seen.Angle(heading, seen.BearingTo(opponent)))) return false;
  seen.Look(opponent);  // PES reads the opponent's body here and then does not use it
  const float dx = man.x - point.x, dz = man.z - point.z;
  const float own = dz * dz + dx * dx;
  return !(own > own);
}

}  // namespace pes::way_to_point
