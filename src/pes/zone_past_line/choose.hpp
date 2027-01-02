// Which strip past the line shall he take (0x1406966A0)?
//
// Of the strips across the pitch he rates highest, near him and not where the ball is aimed: one no opponent stands in the way of before one
// that is blocked; at the same rating the nearer one, and only if it also opens at least as much from the team's heading.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::zone_past_line {

inline float InOneTurn(float deg) {
  if (0.0f > deg) return deg + 360.0f;
  if (deg >= 360.0f) return deg - 360.0f;
  return deg;
}

// World: see pes_adapter.cpp. `found` is the caller's place: its y stays negative if none was taken. Vec has x, y, z.
template <typename World, typename Vec>
bool TakesAStrip(World& he, Vec& found, const Numbers& n = {}) {
  found.y = -1.0f;
  he.LooksUp();
  int best_rank = 0;
  float best_score = n.no_score, best_far = n.no_distance;
  bool best_blocked = true;
  for (int strip = 0; strip < n.strips; ++strip) {
    const int rank = he.Rank(strip);
    if (rank < n.least_rank) continue;
    const float z = he.StripZ(strip);
    if (std::fabs(he.HisZ() - z) > n.from_him_at_most_m) continue;
    if (n.from_aim_at_least_m > std::fabs(z - he.AimZ())) continue;
    if (best_rank > rank) continue;
    Vec& place = he.Candidate(z);
    bool blocked = false;
    for (int j = 0; j < n.opponents; ++j) {
      const int man = he.Opponent(j);
      if (static_cast<unsigned>(man) > 21) break;
      if (he.IsGoalkeeper(man)) continue;
      if (he.StandsInTheWay(man, n.in_the_way_m)) {
        blocked = true;
        break;
      }
    }
    if (blocked && !best_blocked) continue;

    float from_aim = 0.0f;
    if (!(place.z == he.AimZ() && place.x == he.AimX())) from_aim = he.BearingFromAim(place);
    float off = InOneTurn(from_aim) - InOneTurn(he.TeamHeading());
    if (std::fabs(off) > 180.0f) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
    const float open = std::fabs(off);
    float share = 0.0f;
    // The senses of these are PES's: they decide which way a number that is not one goes.
    if (!(0.0f >= open)) share = !(open >= n.angle_full_deg) ? open / n.angle_full_deg : 1.0f;
    float score = share * n.angle_score;
    if ((0.0f > he.AimZ()) != (0.0f > place.z) && !(std::fabs(place.z) <= n.other_side_from_m)) score = n.angle_score;
    const float far = std::fabs(he.HisZ() - z);
    if (rank == best_rank && (far > best_far || best_score > score)) continue;
    if (&found != &place) found = place;
    best_rank = rank;
    best_far = far;
    best_score = score;
    best_blocked = blocked;
  }
  return 0.0f <= found.y;
}

}  // namespace pes::zone_past_line
