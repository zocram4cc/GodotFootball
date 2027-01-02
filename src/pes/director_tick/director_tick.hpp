// One tick of the object at whatever PES's 0x140928FC0 runs (it looks like the director of the pictures: OPEN). In one kind of stoppage
// a man who asks for it gets a view of his own; else the usual choice is made. The other cases of PES's switch are never reached: the
// number it switches on is 2 in that one kind and 0 otherwise.
#pragma once

#include "numbers.hpp"

namespace pes::director_tick {

template <typename He>
void LookAtTheManOfTheStoppage(He& he, const Numbers& n) {
  if (he.MatchState() != n.running) return;
  if (!(n.latest_time >= he.Time())) return;  // also for a time that is not a number
  const float across = he.Across();
  if (!he.HasAMan()) return;
  he.TakeTheMan();
  if (he.HisOwnView() != 0) {
    he.SetViewKind(he.HisViewOption() != 0 ? 2 : 3);
    he.SetViewMode(he.ModeOfTheOption(he.HisViewOption()));
    he.SetPoint(n.far_away, across);
    he.SetBlend(he.HisOwnView());
    return;
  }
  if (!(he.HisX() < 0.f)) return;
  he.OpenTheScope();
  he.SetViewKind(he.Asks(n.asked_first) ? 3 : 2);
  he.SetViewMode(2);
  he.SetPoint(n.far_away, across);
  he.SetBlend(n.blend);
  he.CloseTheScope();
}

template <typename He>
void Tick(He& he, const Numbers& n) {
  if (he.MatchState() == n.running) he.LookUpTheSide();
  if (!he.IsOn()) return;
  const bool special = he.StoppageKind() == n.special_kind;
  he.Prepare();
  if (special) {
    LookAtTheManOfTheStoppage(he, n);
  } else {
    he.ChooseAsUsual();
  }
  he.ForgetTheLast();
  he.Gather();
  if (he.Pass() != n.no_extra_pass) he.ExtraPass();
  he.Apply();
}

}  // namespace pes::director_tick
