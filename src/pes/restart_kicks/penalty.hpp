// The penalty: after one second he shoots where 0x142134A40 aims, unless the match holds the kick.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

template <class Man>
void Penalty(Man& he) {
  if (he.Waited() < Whole(float(he.TicksPerSecond()) * kNumbers.penalty_wait_s)) return;
  if (he.IsTheMatchHoldingIt() && (he.HoldsForTheFirstReason() || he.HoldsForTheSecondReason())) {
    he.ResetAnswer();
    return;
  }
  he.ShootThePenalty();
}

}  // namespace pes::restart_kicks
