// Whether the noted place in front of goal is ahead of a man and empty (PES's rules). No address of PES's here.
#pragma once

namespace pes::target_ahead_empty {

struct Numbers {
  int team_state = 2;      // OPEN: the team's +0xA508 must be this
  float margin = -5;       // what PES's "is it ahead" is asked with
};
inline constexpr Numbers kPes;

template <class Man>
bool Holds(Man& he, const Numbers& n = kPes) {
  if (he.TeamState() != n.team_state) return false;
  if (!he.IsTheNotedPlaceAhead(n.margin)) return false;
  return he.IsTheNotedPlaceBeforeTheGoalArea() && he.NobodyCountedAtTheNotedPlace();
}

}  // namespace pes::target_ahead_empty
