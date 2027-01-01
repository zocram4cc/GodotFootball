// May this man be sent a long ball? Rules only; pes_adapter.cpp answers the questions from PES's match. README.md says them in words.
// "The target" is where the man will be in one second.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::long_mate {

// A carrier out on a flank does not switch to the far flank.
template <typename Him>
bool IsASwitchFromFlankToFlank(Him& he, const Numbers& n) {
  const float me = he.CarrierAcross(), target = he.TargetAcross();
  if (!(std::fabs(me) > he.HalfLength() * n.own_flank) || !(std::fabs(target) > he.GoalAreaHalfWidth())) return false;
  const float my_side = 0 > me ? -1.f : 1.f, its_side = 0 > target ? -1.f : 1.f;
  return my_side != its_side;
}

// The usual long ball.
template <typename Him>
bool IsRuledOut(Him& he, const Numbers& n) {
  return n.shortest_m > he.DistanceFromTheBall();
}

// The other kind (third argument): nobody of theirs may be in place past the target, and it may not be a long way across.
template <typename Him>
bool IsRuledOutForTheOtherKind(Him& he, const Numbers& n) {
  if (n.other_shortest_m > he.DistanceFromTheBall()) return true;
  if (he.CarrierKmh() > n.running_kmh && he.DegreesHeRunsFromTheAttack() > n.running_off_deg) return true;
  he.FindTheOpponentBeyond(n.beyond_across_m);
  if (!he.AsksNothingOfTheOpponentBeyond()) {
    if (he.IsTheOpponentBeyondFartherUpBy(n.beyond_farther_m)) return true;
    if (n.beyond_heading_deg > he.DegreesFromTheWayOfTheAttack() && n.beyond_across_ball_m > he.AcrossFromTheBall()) return true;
  }
  return he.AheadOfTheBallAlongThePitch() > n.other_across_most_m;  // along the length
}

template <typename Him>
bool MayGetALongBall(Him& he, const Numbers& n, bool other_kind, bool keeps_to_the_attacking_area) {
  if (!he.CanBeGotTo() || he.IsAGoalkeeper()) return false;
  if (IsASwitchFromFlankToFlank(he, n)) return false;
  if (other_kind ? IsRuledOutForTheOtherKind(he, n) : IsRuledOut(he, n)) return false;
  if (he.AcrossFromTheBall() > he.HalfWidth() * n.across_most) return false;
  const bool free_of_facing = he.AsksNothingOfTheOpponentBeyond();  // the same byte of the view lifts both
  if (!free_of_facing && he.DegreesFromWhereTheCarrierFaces() > n.facing_off_deg) return false;
  if (free_of_facing) {
    // a central target wants the man already past a line of the other team
    if ((he.HalfWidth() + he.HalfWidth()) / 3 > std::fabs(he.TargetAcross()) && !he.IsBeyondTheirLine()) return false;
  } else {
    if (he.IsNotFartherUpThanTheCarrierBy(n.mate_ahead_m)) return false;
    if (n.mate_from_goal_squared > he.RankedSquaredFromTheGoal()) return false;
  }
  // A man who is on one of two moves (30, 31) with the team's word 7 for him is taken as he is; so is the plan's choice 6.
  if (!he.IsOnTheCalledRun() && !free_of_facing && !he.IsThePlanSix()) {
    if (he.SquaredToHisNearestMate() > n.lone_squared) return false;
    if (he.OpponentsAround(n.crowd_within_m) > n.crowd_most) return false;
  }
  if (keeps_to_the_attacking_area) {
    const float middle = he.HalfWidth() * n.area_centre, target = std::fabs(he.TargetAcross());
    if (he.AttacksThroughTheCentre()) {
      if (target > middle) return false;
    } else {
      if (middle > target) return false;
      if (target > middle && std::fabs(he.CarrierAcross()) > target) return false;  // wider than the carrier himself
    }
  }
  return he.IsTheWayOutFree(n);
}

}  // namespace pes::long_mate
