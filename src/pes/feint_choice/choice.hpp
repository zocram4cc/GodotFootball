// Whether the man at the ball looks for a feint (PES 0x14212C0F0), and which ways of building one he tries (0x14212CB30).
#pragma once

#include "numbers.hpp"

namespace pes::feint_choice {

// He looks for one only when none was aimed within the last second, his motion allows it, nothing of the team's plan forbids it,
// and an opponent is near.
template <class Man>
bool FindsAFeint(Man& he) {
  he.LookHimUp();
  if (he.HasAnAimedMove() && he.TicksPerSecond() > he.TicksSinceItWasAimed()) return false;
  if (he.Motion() == kNumbers.barred_motion) return false;
  if (he.ClipForbids()) return false;
  if (he.ThePlanForbids()) return false;
  if (he.ClipAsksForAnEvent() && !he.HasTheEvent()) return false;
  if (he.Level() < kNumbers.level_at_least) return false;
  if (he.ActionForbids()) return false;
  const int clip = he.Clip();
  if (clip == kNumbers.barred_clip || (clip >= kNumbers.barred_clip_from && clip <= kNumbers.barred_clip_to)) return false;
  if (he.ClipForbidsAsAnAction()) return false;
  return !(he.NearestOpponent() > kNumbers.opponent_within);
}

// The first way that answers wins.
template <class Man>
bool BuildsAFeint(Man& he) {
  he.LookUpHisSide();
  if (he.AttackState() == kNumbers.attack_state_feinting) return he.FirstWay() || he.SecondWay() || he.ThirdWay() || he.FourthWay();
  if (he.AttackState() != kNumbers.attack_state_some) return false;
  return he.ThirdWay() || he.FourthWay();
}

}  // namespace pes::feint_choice
