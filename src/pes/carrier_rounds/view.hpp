// What does he see? His surroundings are looked at afresh, and two questions set: is the way to goal open for a shot-like action
// (within 30 m), and must the record of passes be heeded deep in his own end.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::carrier_rounds {

template <typename He>
bool IsTheGoalOpenToHim(He& he, const Numbers& n) {
  const float squared = he.SquaredFromWhereHeWillBeToTheGoal(n.ahead_divisor);
  if (!he.AroundHimAllows() || !(n.near_goal_squared > squared)) return false;
  bool open = he.LaneToGoalIsFree(n);
  const float reach = he.ShotReach();
  if (reach * reach > squared) {
    const float off = he.FacingOffTheGoal();
    if (he.SenseFlag(0x6E)) open = true;
    else if ((he.SenseFlag(0x6C) ? n.facing_goal_flagged : n.facing_goal) > off) open = true;
  }
  return open;
}

template <typename He>
void LookAround(He& he, const Numbers& n, uint32_t due) {
  he.LookAtTheOpponents();
  he.LookAtTheMen();
  if (due & n.due_to_goal) {
    he.SetGoalOpen(0);
    if (IsTheGoalOpenToHim(he, n)) he.SetGoalOpen(1);
  }
  if (due & n.due_passes) he.LookAtThePasses(due);
  if (!(due & n.due_record) && !he.RecordIsEmpty()) return;
  he.UpdateTheRecord();
  if (!(he.HalfLength() * n.own_third_share / n.thirds > he.AttackwardPosition())) return;
  if (he.RecordValue() == 0) return;
  if (!he.HasAPass(n.last_option)) he.SetHurry();
}

}  // namespace pes::carrier_rounds
