// How much time does he take himself? From 1 (all he likes) to 4 (none): deep positions, pressure on the way ahead, and a side that
// trails late in a half make it shorter.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::carrier_rounds {

template <typename He>
int HowPressedIsHe(He& he, const Numbers& n) {
  if (he.Before() == 4) return 4;
  if (he.AroundHimLetsHimTurn()) {
    float off = he.Facing() - he.OtherDirection();
    if (std::fabs(off) > n.half_circle) off = off - (0.f <= off ? 1.f : -1.f) * n.full_circle;
    if (n.turned_from_course > std::fabs(off)) return 4;  // here and below: the side PES takes for a value that is not a number
  }
  const int before = he.Before();
  if (before == 3 || he.AttackwardPosition() > he.FieldLine() || he.ViewValue(0xB58) + n.other_goal_margin > he.ViewValue(0xB3C))
    return 3;
  if (he.TeamPlanValue() >= n.team_plan_pressed || before == 2) return 2;

  if (he.NobodyNeededToBeFirstAhead(n)) return 2;
  const uint32_t minutes = he.Minutes();
  if (he.HisTeamHasLess(n.staff_value)) {
    const int period = he.Period();
    if (period == n.early_period && !(minutes < n.early_minutes)) return 2;
    if (period == n.late_period && !(minutes < n.late_minutes)) return 2;
  }
  if (he.MenInTheSectorAhead(n) <= 1) return 2;
  if (he.SideValue() < n.side_value_below && he.KindOfTeams() == n.kind_of_teams && he.JustGotIt()) return 0;
  return 1;
}

}  // namespace pes::carrier_rounds
