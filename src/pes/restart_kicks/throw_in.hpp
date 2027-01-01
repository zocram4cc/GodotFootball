// The throw-in: to the man 0x142135700 names, else to the nearest free mate.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

// A long thrower (skill 19), or a thrower who has waited three seconds, may take the second choice too.
template <class Man>
void ThrowIn(Man& he) {
  he.LookFromTheTouchline();
  bool may_take_another = he.TicksPerSecond() * uint32_t(kNumbers.throw_hurried_s) <= he.Waited();
  if (he.HasTheLongThrow()) may_take_another = true;
  uint32_t man = he.FirstChoice();
  if (may_take_another && man > kNumbers.kNoMan) man = he.AnotherChoice();
  if (man <= kNumbers.kNoMan) {
    if (Whole(float(he.TicksPerSecond()) * kNumbers.throw_to_a_caller_s) > he.Waited()) return;
    he.AnswerThrowTo(man);
    return;
  }
  const float patience = he.IsCalled() ? kNumbers.throw_give_up_called_s : kNumbers.throw_give_up_s;
  he.ListTheMates();
  for (int k = 0; k < kNumbers.kTeamSize; ++k) {
    const uint32_t mate = he.NearMate(k);
    if (mate > kNumbers.kNoMan || !he.CanReach(mate % kNumbers.kTeamSize) || he.IsTakenUp(mate)) continue;
    // A free mate: early on he only holds the ball towards him.
    const bool now = Whole(he.TicksPerSecondF() * patience + kNumbers.rounding) <= he.Waited();
    he.AnswerThrow(now ? kPassTo : kHoldTheThrow, k);
    return;
  }
  if (Whole(he.TicksPerSecondF() * patience + kNumbers.rounding) < he.Waited()) he.AnswerThrowToNobody();
}

}  // namespace pes::restart_kicks
