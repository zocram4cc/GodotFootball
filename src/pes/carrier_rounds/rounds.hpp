// The round of his thoughts: which of the 25 kinds are thought through now, and what each leaves.
#pragma once

#include "numbers.hpp"

namespace pes::carrier_rounds {

// With both flags every thought due runs; with one of them only the even or only the odd places of the order.
template <typename He>
bool IsItsTurn(He& he, const Numbers& n, int place) {
  if (he.Due(n.every_frame) && he.Due(n.sometimes)) return true;
  if (he.Due(n.every_frame) && (place & 1) == 0) return true;
  return he.Due(n.sometimes) && (place & 1) != 0;
}

template <typename He>
void GoThroughHisThoughts(He& he, const Numbers& n) {
  if (he.Due(n.every_frame)) he.MarkAllNotRun();
  for (int place = 0; place < n.thoughts; ++place) {
    const int kind = he.KindAt(place);
    if (kind == n.thoughts) break;
    if (!he.Take(kind)) continue;
    he.Prepare(kind);
    if (!IsItsTurn(he, n, place)) continue;
    he.MarkRun(kind);
    he.ThinkItThrough(kind);
    he.KeepTheResult(kind);
  }
  if (!he.Due(n.sometimes)) return;
  for (int kind = 0; kind < n.thoughts; ++kind)
    if (he.NotRun(kind)) he.KeepNothing(kind);
}

// Must he not wait? Set from how far the direction he carries the ball to is off, by the level.
template <typename He>
void MayHeNotWait(He& he, const Numbers& n) {
  he.ClearTurns();
  if (he.CarryHasADirection() && he.CarryKind() == 3) he.SetTurns();
  he.SetHurry(he.ViewSaysHurry());
  const int level = he.Level();
  const auto over = [&](float degrees) { return !(he.Turn() <= degrees); };
  const auto hurry_if = [&](bool yes) {
    if (yes) he.SetHurry(1);
  };
  if (level == 0) {
    hurry_if(over(n.level_zero_turn));
  } else if (level == 3) {
    if (he.ViewValue(0x34) != 0) hurry_if(over(he.SenseFlag() ? n.level_three_turn : n.level_three_turn_unflagged));
  } else if (level == 4) {
    if (!he.SenseFlag()) return;
    if (he.ViewValue(0x30) != 0) hurry_if(over(n.level_four_turn_one));
    if (!(he.ViewValue(0x30) < n.level_four_twice)) hurry_if(over(n.level_four_turn_two));
  } else {
    if (he.ViewValue(0x38) != 0) hurry_if(over(n.other_turn_first));
    if (he.ViewValue(0x34) != 0) hurry_if(over(he.SenseFlag() ? n.other_turn : n.other_turn_unflagged));
    if (he.ViewValue(0x30) != 0) he.SetHurry(1);
    if (he.InfoSaysStrict()) he.SetHurry(1);
    if (!(he.HisAbility() > 0.f)) hurry_if(over(n.facing_turn));
  }
}

}  // namespace pes::carrier_rounds
