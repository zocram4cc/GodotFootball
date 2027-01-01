// Whether a man may run onto a ball that is meant for the middle, deep in the other half.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::run_into_the_middle {

template <typename He>
bool MayRunThere(He& he, const Numbers& n = kPes) {
  he.LookAtHisSide();
  if (!(std::abs(he.TargetZ()) <= n.middle_m)) return false;
  const float along = float(he.Direction()) * he.TargetX();
  if (he.BoxLine() - n.deep_of_line_m > along) return false;
  if (!he.IsShortOfTheirs(n.line_slack_m)) return false;
  const float bearing = he.BearingOfTheTarget();
  if (std::abs(he.OffTheAttack(bearing)) > n.off_attack_deg) return false;
  const float squared = he.SquaredFromTheTarget();
  if (n.nearest_squared_m2 > squared || !(squared <= n.farthest_squared_m2)) return false;
  if (!he.FindTheGiver()) return false;  // 0x140A63020
  if (std::abs(he.GiverOffHim()) > n.giver_faces_deg) return false;
  const float distance = std::sqrt(squared);
  if (he.SomebodyInTheCone(bearing, n)) return false;
  he.LeaveOutOne();  // 0x140A62850
  constexpr int kTeamSize = 11;
  for (int nth = 0; nth < kTeamSize; ++nth) {
    if (!he.IsAnOpponent(nth)) continue;
    if (float(he.Direction()) * he.OpponentX() > float(he.Direction()) * he.TargetX()) continue;  // beyond the place
    if (std::abs(he.OpponentOffTheWay(bearing)) > n.opponent_cone_deg) continue;
    if (he.OpponentIsInTheWay(bearing, n.opponent_wide_m, distance)) return false;
  }
  return true;
}

}  // namespace pes::run_into_the_middle
