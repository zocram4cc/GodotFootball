// A yes-or-no of how a man will see the goal where he is in so many ticks (PES's rule). No address of PES's here.
#pragma once
#include <cstdint>

namespace pes::goal_view_ahead {

// `View` makes PES's view of the goal from a place and asks it (0x1406997A0; what it tests is OPEN).
template <class View>
bool Holds(View& view, uint32_t ticks) {
  view.LookAtHim();
  view.PlaceHimIn(ticks);
  view.ListAroundTheGoal();
  view.LookFromThere();
  return view.Answers();
}

}  // namespace pes::goal_view_ahead
