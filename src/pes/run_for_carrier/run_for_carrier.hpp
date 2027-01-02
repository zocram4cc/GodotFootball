// May a man make this run, on the way the man with the ball is facing? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once

#include "numbers.hpp"

namespace pes::run_for_carrier {

template <typename Him>
bool MayRun(Him& he, const Numbers& n) {
  if (he.Made() > n.most_made) return false;
  if (he.IsCalledToAbout(n.called_across_m)) return true;
  if (he.FirstSquared() > n.first_squared_most || he.SecondSquared() > n.second_squared_most) return false;
  he.LooksAtTheAttack();
  if (n.off_the_attack_least_deg > he.FirstDegreesOffTheAttack()) return false;
  if (he.SecondDegreesOffTheAttack() > n.off_the_attack_most_deg) return false;
  if (he.IsAnOpponentOnTheWay(n.sector_deg, n.sector_more_m)) return false;
  if (!he.FindsTheCarrier()) return false;
  return !(he.DegreesTheCarrierIsTurnedAway() > n.carrier_turned_most_deg);  // one that is not a number passes, as in PES
}

}  // namespace pes::run_for_carrier
