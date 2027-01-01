// The corner: a short one when a mate comes for it or the tick says so, otherwise the cross to the chosen man.
#pragma once

#include "numbers.hpp"

namespace pes::restart_kicks {

// Whether this corner is played short is decided by the tick it was given at, not by the dice: 50 in 100 for a side that builds up
// short, 10 for one that plays long.
template <class Man>
bool WantsItShort(Man& he, uint32_t tick) {
  return tick % 100 < (he.BuildsUpShort() ? kNumbers.short_in_100_build_up_short : kNumbers.short_in_100_build_up_long);
}

// He waits 2 s (7 s when a mate is coming), then plays to the first man of his side's list if that is safe.
template <class Man>
void ShortCorner(Man& he, bool someone_comes) {
  const uint32_t mate = he.ShortMate();
  if (mate > kNumbers.kNoMan) return;
  if (!someone_comes) {
    he.AnswerCallShort();
    return;
  }
  if (!(he.ShortMateDistanceSquared() <= kNumbers.short_mate_within_squared)) return;
  if (he.PassRating(mate) < kNumbers.short_pass_open) return;
  if (he.HasAnOpponentNear(mate)) {
    const float from_rating = he.PassDanger() * kNumbers.short_danger_per_rating;
    float keep = kNumbers.short_danger_most;
    if (!(from_rating > kNumbers.short_danger_most)) keep = kNumbers.short_danger_least > from_rating ? kNumbers.short_danger_least : from_rating;
    if (keep * keep >= he.NearestOpponentSquared(mate)) return;
  }
  he.AnswerPassToTheShortMate();
}

template <class Man>
void Corner(Man& he) {
  he.LookUpHisMotion();
  const uint32_t tick = he.TickOfTheCorner();
  if (WantsItShort(he, tick)) {
    const bool someone_comes = he.HasAMateComingShort();
    const float wait = someone_comes ? kNumbers.short_wait_someone_comes_s : kNumbers.short_wait_s;
    if (he.Waited() != 0) {
      const float ticks = he.TicksPerSecondF() * wait;
      if (he.Waited() < Whole(ticks + kNumbers.rounding)) {
        ShortCorner(he, someone_comes);
        return;
      }
    }
  }
  if (Whole(float(he.TicksPerSecond()) * kNumbers.cross_wait_s) > he.Waited()) return;
  const uint32_t man = he.CrossChoice();
  if (man <= kNumbers.kNoMan) {
    he.AnswerCross(man);
    return;
  }
  // Nobody to cross to: after five seconds, if 140A84F20's second number is 0, he takes the first mate who can be reached.
  if (he.BallCode() != 0) return;
  if (he.Waited() <= he.TicksPerSecond() * uint32_t(kNumbers.give_up_s)) return;
  int last = 0;
  for (uint32_t k = 0; k < kNumbers.kTeamSize; ++k) {
    last = he.ListedMate(k);
    if (uint32_t(last) <= kNumbers.kNoMan && he.IsOnThePitch(uint32_t(last)) && he.CanReach(uint32_t(last) % kNumbers.kTeamSize)) break;
  }
  if (uint32_t(last) > kNumbers.kNoMan) {  // unreachable with a list of men alone; PES guards it
    he.AnswerCrossUnchosen();
    return;
  }
  he.AnswerPass(uint32_t(last), he.ListedDistance(last) > kNumbers.high_beyond_m ? kLofted : kFeet);
}

}  // namespace pes::restart_kicks
