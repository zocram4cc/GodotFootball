// What the man at the ball makes of his senses before he thinks of anything: a plan, and whether his way to its place is open. No address of PES's
// here; `Planner` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_think {

// The way ahead of him on his plan: looked at in a cone from him towards the plan's place.
struct Cone {
  float reach_part = 3, shortest_m = 6, longest_m = 15;  // as long as a third of the way to the place, within these
  float angle_deg = 60;
  float unknown = 1;  // OPEN: the last value PES gives its cone
};
inline constexpr Cone kCone;
inline constexpr int kTooManyInTheWay = 2, kTooManyOnHim = 2;  // opponents

inline float ReachOfTheCone(float to_the_place_m, const Cone& cone = kCone) {
  const float part = to_the_place_m / cone.reach_part;
  if (part > cone.longest_m) return cone.longest_m;
  return cone.shortest_m > part ? cone.shortest_m : part;  // a NaN stays one, as in PES
}

// His plan for this think. A human's man makes none.
template <class Planner>
void MakeHisPlan(Planner& he) {
  if (he.IsSteeredByHuman()) return;
  he.PreparePlans();
  he.ChooseThePlan();  // carrier_plan
  he.FollowThePlan();  // where it takes him
  he.SetWayOpen(he.OpponentsInTheCone(kCone) < kTooManyInTheWay && he.OpponentsOnHim() < kTooManyOnHim && !he.IsJostled() &&
                !(he.HasTheMiddleShotPlan() && he.IsPlacedForTheShot()));
}

}  // namespace pes::carrier_think
