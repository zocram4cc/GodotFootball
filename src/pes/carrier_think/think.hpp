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

}  // namespace pes::carrier_think
