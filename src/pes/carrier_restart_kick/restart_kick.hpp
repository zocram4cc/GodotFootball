// The thought of the man at a restart (PES's rules): when he is ready, the kick of the restart's kind decides. No address of PES's here.
#pragma once

#include <cstdint>

namespace pes::carrier_restart_kick {

// PES's restart numbers.
enum Restart : int { kKickOff = 1, kThrowIn = 2, kGoalKick = 3, kCorner = 4, kFreeKick = 5, kPenalty = 6 };

// Whether he may act. At a free kick with a second man: each of the two only at his own step, and a flag of his own makes him go at once.
template <class Man>
bool IsReady(Man& he) {
  const bool held_back = he.IsHeldBack(), other_held_back = he.IsHeldBackToo();
  if (!he.IsAtAFreeKickOfTwo()) return !held_back;
  if (he.IsTheTaker()) {
    if (he.SecondMansStep()) return false;
    if (he.GoesAtOnce()) return true;
    if (he.IsSteeredSecondMan() && !he.SecondMansKick()) return false;
  } else {
    if (!he.IsTheSecondMan() || !he.SecondMansStep() || he.SecondMansKick()) return false;
    if (he.GoesAtOnce()) return true;
  }
  return !(held_back && other_held_back);
}

template <class Man>
void ThinkOfTheRestart(Man& he) {
  if (!he.IsARestartOn()) return;
  he.NoteTheWait();
  if (!IsReady(he) && !he.IsCalledOnAnyway()) return;
  he.CountTheThought();
  const int restart = he.RestartKind();
  if (restart != kFreeKick && !he.IsTheTaker()) return;  // a free kick's thought is also the second man's
  switch (restart) {
    case kThrowIn: he.ThrowIn(); break;
    case kGoalKick: he.GoalKick(); break;
    case kCorner: he.Corner(); break;
    case kFreeKick: he.FreeKick(); break;
    case kPenalty: he.Penalty(); break;
    default: he.KickOff(); break;
  }
}

}  // namespace pes::carrier_restart_kick
