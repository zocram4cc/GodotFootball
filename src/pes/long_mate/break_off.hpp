// Has the man on the ball a reason to break off the kick he has decided on? Rules only; pes_adapter.cpp answers the questions.
#pragma once
#include "numbers.hpp"

namespace pes::long_mate {

template <typename Him>
bool FindsAReasonToBreakOff(Him& he, const Numbers& n) {
  if (he.IsTheLevelTwoOrAbove()) return false;
  if (he.WaitsForRoom() && he.HasRoom()) return false;
  if (he.HasChosenWhatIsNeverBrokenOff()) return false;
  if (he.IsKicking() && !he.HasTimeToStop(n.kick_left_s)) return false;
  bool reason = false;
  if (he.IsInAKickingMove()) {
    if (he.HasThePlaceMoved(n.place_moved_squared)) reason = true;
    if (he.IsHisMoveOneToStop()) reason = true;
    if (he.HasSomethingElseHappened()) reason = true;
  }
  if (he.HasChosenOneWithoutItsMark()) reason = true;
  if (he.IsTheChoiceWithNoPlan()) return reason;
  // A pass to a man's feet that has gone bad.
  if (!he.StillMeansAPassToFeet()) return reason;
  if (!he.CanHisManBeGotTo()) return true;
  if (he.Openness() <= 0) reason = true;
  if (he.WantsAnOpenMan() && he.Openness() <= n.how_poor) reason = true;
  if (he.PassDifficulty() > n.pass_difficulty) reason = true;
  return reason;
}

}  // namespace pes::long_mate
