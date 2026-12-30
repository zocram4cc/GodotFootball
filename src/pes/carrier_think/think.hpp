// One think of the man at the ball: PES's steps in their order, from what he sees to the command. No address of PES's here; `Brain` is the man's brain
// for the ball as pes_adapter.cpp shows it.
#pragma once

namespace pes::carrier_think {

inline constexpr float kAfterAKick_s = 0.1f;  // so long after his own kick began he thinks of nothing new
inline constexpr int kThingsInOrder = 3, kThingsWeighed = 4;  // the parts of a think that are due (0x142117370)

// What he would do now, of everything he can think of.
template <class Brain>
void Decide(Brain& he) {
  he.ForgetHisChoice();
  if (!he.IsSteeredByHuman()) he.KeepACarryReady();  // so that he has something to do before anything else is old enough to act on
  if (he.HasKickedWithin(kAfterAKick_s)) return;
  if (!he.IsDue(kThingsInOrder) && !he.IsDue(kThingsWeighed)) return;
  if (he.IsDue(kThingsInOrder)) he.PutHisThoughtsInOrder();  // by his plan: carrier_list
  he.ThinkHisThoughts();                                     // each pass, shot, cross: carrier_passes, carrier_shot, ...
  if (he.IsToChoose()) he.Choose();                          // the first no rule forbids: carrier_choice
}

// A whole think. Answers whether there is a command.
template <class Brain>
bool Think(Brain& he) {
  if (he.HasTouchedTheBallWithAKick()) he.NoteTheKick();
  if (he.IsOn()) {  // a brain that is off leaves its last command as it is
    he.LookAround();  // the passes he has, the stage of the attack, his plan (carrier_passes, carrier_plan)
    if (he.IsKicking()) {
      he.GoThroughWithTheKick();  // the kick writes its own command
    } else {
      Decide(he);
      he.ClearTheCommand();
      if (he.HasChosen()) he.GiveTheCommand();
    }
  }
  return he.HasACommand();
}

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
  return part > cone.shortest_m ? part : cone.shortest_m;
}

// His plan for this think (a human's man makes none), and whether his way to its place is open.
template <class Brain>
void MakeHisPlan(Brain& he) {
  if (he.IsSteeredByHuman()) return;
  he.PreparePlans();
  he.ChooseThePlan();  // carrier_plan
  he.FollowThePlan();  // where it takes him
  he.SetWayOpen(he.OpponentsInTheCone(kCone) < kTooManyInTheWay && he.OpponentsOnHim() < kTooManyOnHim && !he.IsJostled() &&
                !(he.HasTheMiddleShotPlan() && he.IsPlacedForTheShot()));
}

}  // namespace pes::carrier_think
