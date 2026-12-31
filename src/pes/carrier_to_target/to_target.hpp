// The thought of the man a ball behind the line is meant for (PES's rules). No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_to_target {

// With the plan to play behind their line and a man it is meant for: pass it to him if he can get it, else take it towards him.
template <class Man>
void ThinkOfTheManAimedFor(Man& he) {
  if (!he.PlansToPlayBehindTheLine() || !he.AimsAtAnotherMan()) return;
  if (he.HasTheBall() && he.HeCanGetIt()) he.PassToHim();
  else he.CarryTowardsHim();
}

}  // namespace pes::carrier_to_target
