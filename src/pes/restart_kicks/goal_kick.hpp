// The goal kick of a computer side: a pass to one mate, a wait, a pass to another, and at last a long ball to nobody in particular.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

// The thought keeps which step he is at and since when; each step lasts its own time.
enum GoalKickStep : int { kStart = 0, kLook = 1, kFirstChoice = 2, kHoldBack = 3, kSecondChoice = 4, kKickItLong = 5 };

template <class Man>
void GoalKick(Man& he) {
  if (!he.IsTheComputers()) return;
  const uint32_t lasted = he.Waited() - he.StepBegan();
  const auto longer_than = [&](float seconds_times_ticks) { return Whole(seconds_times_ticks + kNumbers.goal_kick_rounding) > lasted; };
  switch (he.Step()) {
    case kStart:
      he.BeginStepNow();
      if (!he.HasAMateOnThePitch()) he.GoTo(kKickItLong);
      he.GoTo(kLook);  // PES goes on to look even with no mate
      break;
    case kLook:
      if (longer_than(he.TicksPerSecondF() * kNumbers.goal_kick_look_s)) return;
      he.BeginStepNow();
      he.GoTo(kFirstChoice);
      break;
    case kFirstChoice:
      if (longer_than(he.TicksPerSecondF() * kNumbers.goal_kick_first_s)) {
        const uint32_t man = he.FirstChoice();
        if (man <= kNumbers.kNoMan) he.AnswerPass(man, kFeet);
        return;
      }
      he.BeginStepNow();
      he.GoTo(he.IsTheMatchAtOne() && he.IsUnhurried() ? kHoldBack : kSecondChoice);
      break;
    case kHoldBack:
      if (!he.IsCalled()) {
        if (he.IsTheMatchAtOne()) he.AnswerAct(kAct11);
        if (longer_than(he.TicksPerSecondF() * kNumbers.goal_kick_wait_s)) return;
      }
      he.BeginStepNow();
      he.GoTo(kSecondChoice);
      break;
    case kSecondChoice:
      if (longer_than(he.TicksPerSecondF() * kNumbers.goal_kick_second_s)) {
        const uint32_t man = he.SecondChoice();
        if (man <= kNumbers.kNoMan) he.AnswerLongTo(man);
        return;
      }
      he.BeginStepNow();
      he.GoTo(kKickItLong);
      break;
    case kKickItLong: he.AnswerLongTo(255); break;
    default: break;
  }
}

}  // namespace pes::restart_kicks
