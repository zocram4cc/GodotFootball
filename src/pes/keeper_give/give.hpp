// Whom the goalkeeper gives the ball to: a throw (0x14050A4A0), a long throw (0x140509F60), a low punt (0x14050A210). 255 for nobody.
//
// Each looks at his own side's men from the nearest, inside the distances his settings give, who take part and do not stand too far off the
// way the side attacks. Of those he takes the one whose worth against the other side (0x140A4DCC0) is lowest.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_give {

// World: ManAt(i), FarSquared(i), TakesPart(man), Worth(man), TurnedAway(man) (degrees), InPlay(), IsCutOut(man).
template <typename World, typename Visit>
void ForEachManInReach(World& he, float least_m, float most_m, const Numbers& n, const Visit& visit) {
  for (int i = 0; i < n.men; ++i) {
    const int man = he.ManAt(i);
    if (uint32_t(man) > 21 || !he.TakesPart(man)) continue;
    if (he.FarSquared(i) > most_m * most_m) break;  // the list runs from the nearest
    if (least_m * least_m > he.FarSquared(i)) continue;
    visit(man);
  }
}

// A man is the better one when his worth is lower.
template <typename World>
void TakeTheLowerWorth(World& he, int man, uint32_t& best, const Numbers& n) {
  if (best >= 22 || best == n.nobody) {
    best = uint32_t(man);
    return;
  }
  const float his = he.Worth(man);
  if (he.Worth(int(best)) > his) best = uint32_t(man);
}

template <typename World>
uint32_t ManForTheThrow(World& he, const Numbers& n = {}) {
  he.LooksUp();
  uint32_t best = n.nobody;
  ForEachManInReach(he, he.ThrowLeast(), he.ThrowMost(), n, [&](int man) {
    if (he.InPlay() && he.IsCutOut(man, n)) return;
    if (he.TurnedAway(man) > n.turned_deg) return;
    TakeTheLowerWorth(he, man, best, n);
  });
  return best;
}

template <typename World>
uint32_t ManForTheLongThrow(World& he, const Numbers& n = {}) {
  he.LooksUp();
  const float added = he.SideStateIsOne() ? n.state_adds : 0.0f;  // OPEN: what 0x140A62180 answers
  uint32_t best = n.nobody;
  float best_worth = n.no_score_yet;
  ForEachManInReach(he, he.LongLeast(), he.LongMost(), n, [&](int man) {
    const float worth = he.Worth(man);
    if (added + he.LongWorthAtLeast() > worth) return;
    if (he.TurnedAway(man) > n.turned_deg) return;
    if (best > 21) {
      best = uint32_t(man);  // PES does not note the first one's worth
    } else if (best_worth > worth) {  // PES's jbe at 0x14050A205: a worth that is not a number takes nobody's place
      best = uint32_t(man);
      best_worth = worth;
    }
  });
  return best;
}

template <typename World>
uint32_t ManForTheLowPunt(World& he, const Numbers& n = {}) {
  he.LooksUp();
  uint32_t best = n.nobody;
  ForEachManInReach(he, he.PuntLeast(), he.PuntMost(), n, [&](int man) {
    if (he.PuntWorthAtLeast() > he.Worth(man)) return;
    if (he.TurnedAway(man) > n.turned_deg) return;
    TakeTheLowerWorth(he, man, best, n);
  });
  return best;
}

// Whether the goalkeeper takes the order of a field man. World: Play(), Taker(), Side(), HeldByThisSide(), SinceRestart(), TicksPerSecondWhole(),
// SideSwitch(), AimsAtTheirEnd(), InSecondPeriodKind(), Clock(), LateSwitch().
template <typename World>
bool PlaysAsFieldMan(World& he, const FieldManNumbers& n = {}) {
  he.LooksUp();
  bool go_on = false;
  if (he.Play() != 1 && he.Taker() == he.Side()) {
    go_on = true;
  } else if (he.Play() == 1 && he.HeldByThisSide() && !(he.TicksPerSecondWhole() * float(n.freed_after_s) <= he.SinceRestart()) &&
             he.SideSwitch()) {
    go_on = true;
  } else {
    if (!he.SideSwitch()) return false;
    if (he.AimBeyondTheBox()) go_on = true;
  }
  if (!go_on) return false;
  if (!(he.PeriodIs3() && he.Clock() >= n.period_3_from) && he.Clock() < n.late_from) return false;
  return he.LateSwitch();
}

}  // namespace pes::keeper_give
