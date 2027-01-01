// The kick-off: to the mate nearest a spot 15 m behind the ball, or, when the match says so, away the other way.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

// After half a second he passes back. With nobody to choose the pass has no receiver written.
template <class Man>
void KickOff(Man& he) {
  he.ResetAnswer();
  he.LookUpHisSide();
  if (he.IsTheMatchHoldingIt()) return;
  if (he.Waited() < Whole(float(he.TicksPerSecond()) * kNumbers.kick_off_wait_s)) return;
  if (he.PlaysItAway()) {
    he.AnswerTurnAway();
    return;
  }
  he.AnswerPassToNobodyYet();
  if (!he.IsThePassLeftOpen()) return;
  int target = 255;
  float nearest = kNumbers.nearest_to_start;
  he.PutTheSpot();
  for (int k = 0; k < kNumbers.kTeamSize; ++k) {
    const uint32_t man = he.Mate(k);
    if (man > kNumbers.kNoMan || !he.IsOnThePitch(man) || man == he.Player() || !he.CanReach(k)) continue;
    const float far = he.FromTheSpot(man);
    if (far <= nearest) {
      target = int(man);
      nearest = far;
    }
  }
  if (target <= kNumbers.kNoMan) he.AnswerReceiver(target);
}

}  // namespace pes::restart_kicks
