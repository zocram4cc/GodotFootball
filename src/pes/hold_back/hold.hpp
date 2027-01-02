// Should he hold back what he is about to do (0x14062AF10)?
//
// Yes if the man on the ball, of the other side, is about to play it where he can step in; or if a team mate is better placed between the
// point the ball is aimed at and the ball: nearer that point in the same direction, or running while their man cannot keep up.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::hold_back {

// World: see pes_adapter.cpp, one question each.
template <typename World>
bool StepsInOnTheBallCarrier(World& he, int holder, const Numbers& n) {
  he.LooksAtHolder(holder);
  if (he.HolderTouchMotion() && !he.HolderClipAllows()) return false;
  // The senses here are PES's jumps': they decide which way a number that is not one goes.
  if (!(n.facing_within_deg > he.FacingsApart())) return false;
  if (!(he.HolderTurnedFromMe(holder) > n.turned_from_him_over)) return false;
  float way = he.HolderForward();
  const float to_goal = he.WayToHisGoalPoint();
  if (he.HolderIsDeep()) way = he.DeepWay(holder);
  return n.same_way_deg > std::fabs(he.Difference(way, to_goal));
}

// A team mate is better placed: `found`. The list ends the search at its first empty place.
template <typename World>
bool ATeamMateCoversTheAim(World& he, const Numbers& n) {
  he.LooksAtTheList();
  for (int place = 0; place < n.men; ++place) {
    const int man = he.ManAt(place);
    if (uint32_t(man) > 21) break;
    he.LooksAtMate(man);
    if (man != he.Me() && he.MateAction() == n.running_action) {
      const int other = he.TheirManOfNote();  // OPEN: what the other side's +0x78 is
      if (uint32_t(other) > 21) return true;
      if (he.MateIsNotAheadBy(other, n.catch_up_share)) return true;
    }
    const float to_him = he.FromAimToMate();
    const float to_me = he.FromAimToMe();
    const float to_ball = he.FromAimToBall();
    if (!(n.same_way_deg > std::fabs(he.Difference(to_him, to_me)))) continue;
    if (he.MateAction() != n.guarding_action) continue;
    const float his_side = 0.0f > he.Difference(to_ball, to_him) ? -1.0f : 1.0f;
    const float my_side = 0.0f > he.Difference(to_ball, to_me) ? -1.0f : 1.0f;
    if (!((his_side > 0.0f && my_side > 0.0f) || (0.0f > his_side && 0.0f > my_side))) continue;
    if (he.MyDistanceToAimSquared() > he.MateDistanceToAimSquared()) return true;
  }
  return false;
}

template <typename World>
bool HoldsBack(World& he, const Numbers& n = {}) {
  he.LooksUp();
  if (he.HeIsListed()) return false;  // OPEN: which list of his team 0x140A41190 searches
  he.LooksUpHimself();
  const int holder = he.Holder();
  if (uint32_t(holder) <= 21 && he.IsOfTheOtherSide(holder) && StepsInOnTheBallCarrier(he, holder, n)) return true;
  return ATeamMateCoversTheAim(he, n);
}

}  // namespace pes::hold_back
