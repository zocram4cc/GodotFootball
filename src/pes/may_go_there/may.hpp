// Whether a man may go for a point near him: he is near enough, is not running away from it, and no opponent stands in the way.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::may_go_there {

// `one`, `wide`, `other`: three reasons to ask at all (OPEN), `never` forbids it. `wide` also widens the reach.
template <typename He>
bool MayGoThere(He& he, uint8_t percent, uint8_t one, uint8_t wide, uint8_t other, uint8_t never, const Numbers& n = kPes) {
  if (!(percent < n.past_percent)) return false;
  if (one == 0 && wide == 0 && other == wide) return false;
  if (never != 0) return false;
  if (!he.UnknownGate()) return false;  // 0x140593BD0
  const float reach = wide != 0 ? n.within_wide_m : n.within_m;
  he.Look();
  if (!(he.SquaredToThePoint() <= reach * reach)) return false;
  he.LookAtHisTeam();
  if (!he.UnknownOfThePoint(n.unknown_10)) he.TakeThePoint();  // 0x1405976D0, 0x140596560
  const float bearing = he.BearingOfThePoint();
  const float speed = he.Speed(n.speed_made_of_mph);
  if (speed > he.UnknownSpeed(n.unknown_10)) {
    if (std::abs(he.OffHisRun(n.speed_made_of_mph, bearing)) > n.off_his_run_deg) return false;
  }
  he.LookForOpponents(n.opponent_speed);
  constexpr int kTeamSize = 11;
  for (int nth = 0; nth < kTeamSize; ++nth) {
    if (!he.IsAnOpponentToReckonWith(nth)) continue;
    const float off = std::abs(he.OpponentOffThePoint(bearing));
    if (!(n.opponent_cone_deg <= off) && n.opponent_level_m > std::abs(he.OpponentAcross())) return false;
    if (!(he.OpponentCutsItOff() >= 0)) return false;  // 0x14069CD40
  }
  return true;
}

}  // namespace pes::may_go_there
