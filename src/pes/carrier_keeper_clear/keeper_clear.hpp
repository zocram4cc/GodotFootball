// The goalkeeper's thought of getting rid of the ball (PES's rules). No address of PES's here; `Keeper` is the man as pes_adapter.cpp shows him.
#pragma once

namespace pes::carrier_keeper_clear {

struct Numbers {
  float near_his_goal_m = 20;                    // the ball this near his goal ...
  float pressed_within_near_m = 12, pressed_within_m = 15;  // ... presses him with an opponent so near it, else so near
  int only_men_of_his_side = 2;                  // with fewer than so many of his side on the pitch he clears for time (a drill?)
  float shielding_within_m = 20;                 // an opponent this near whom he can only keep the ball from ...
  float shield_clear_of_deg = 10;                // ... heading more than this away from his line
};

inline constexpr Numbers kPes;

template <class Keeper>
void ThinkOfClearing(Keeper& he, const Numbers& n = kPes) {
  he.NoteTheThought();
  if (!he.FindTheOpponentNearestTheBall()) return;
  const bool pressed = he.IsPressed(n);
  if (he.MayTakeHisTime() && he.HasHeldItAWhile() && he.MenOfHisSideOnThePitch() < n.only_men_of_his_side) {
    he.ClearUpTheField();
    return;
  }
  if (pressed) {
    he.Clear();
    return;
  }
  if (he.HasTheBall() && he.AnalysisAllowsShielding() && he.MustShield(n)) he.Shield();
}

}  // namespace pes::carrier_keeper_clear
