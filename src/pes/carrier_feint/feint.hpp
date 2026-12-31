// The thought of a feint (PES's rules): starting one, and going on after it. No address of PES's here; `Man` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_feint {

// Not in one: PES may find one and build it, and a move on the spot is remembered. In one: while his action is still the feint, he carries the ball
// on the way the feint was aimed; it is forgotten once he is on the way out of it or does something else.
template <class Man>
void ThinkOfAFeint(Man& he) {
  if (!he.IsInAFeint()) {
    if (he.FindsAFeint() && he.BuildsIt()) he.RememberIt();
    return;
  }
  if (he.FeintIsOver() || !he.IsFeinting()) he.ForgetIt();
  else he.CarryOnAsItWasAimed();
}

}  // namespace pes::carrier_feint
