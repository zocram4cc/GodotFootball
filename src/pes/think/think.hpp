// His think, the top of it (PES's rules): whether he thinks at all and what follows, and what a goalkeeper is told to do with his body when a ball
// comes at him. No address of PES's here; `Man` is the man as think_adapter.hpp shows him.
#pragma once
#include <cstdint>

#include "../pes_names.hpp"

namespace pes::think {

using namespace pes::defence;

// How his body is to move, over what his action says (the command's +0x8D4). PES's numbers; what each looks like is OPEN.
enum Movement : int { kMovement19 = 19, kMovement20 = 20, kMovement25 = 25, kMovement27 = 27, kMovement28 = 28, kMovement29 = 29 };

struct ThinkNumbers {
  int counter_to_think = 22;             // OPEN: what the match's counter counts
  double hesitates_after_s = 0.2;        // in his state 7 (OPEN) so long, the ball in his own half
  float after_the_touch_s = 0.1f;        // a goalkeeper's mark after his clip's touch
  float turned_away_deg = 90;
  float out_wide_of_the_goal_m = 1;      // a ball so far outside the post
  float at_the_goal_line_m = 0.108685933f;  // and within this of the goal line
  float far_from_him = 2.7f;             // OPEN: what 0x14044E0D0 measures
};
inline constexpr ThinkNumbers kThink;

// The goalkeeper's extra: which movement he is to make for the ball that is coming.
template <class Man>
void MarkTheKeeper(Man& he, const ThinkNumbers& n = kThink) {
  if (!he.AnalysisNamesHisSide()) he.MarkAfterHisTouch(n);
  he.MarkAsTheBallLeaves(n);
  he.MarkByButton();  // a human's keeper against a penalty
}

template <class Man>
void Think(Man& he, const ThinkNumbers& n = kThink) {
  if (!he.HasTeams()) return;
  if (he.MatchCounter() == n.counter_to_think) {
    if (he.ThinksNow()) he.Act();
    else he.GoOn();
  }
  const bool hesitates = he.HesitatesLongerThan(n.hesitates_after_s);
  if (!he.BallIsInTheOtherHalf() && hesitates) he.Mark(kMovement19);
  if (he.IsKeeperOnGuard()) MarkTheKeeper(he, n);
}

}  // namespace pes::think
