// Is the shot in doubt: will somebody meet it before the goalkeeper has to (0x140508600)?
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::keeper_shot {

// One man of the six of a side who get to the shot first.
template <typename World>
bool MayTouchIt(World& he, int side, int place, int man, uint32_t tick, bool at_his_turn, const Numbers& n, bool& doubt) {
  he.LooksAtMan(man);
  const int action = he.ManAction();
  if (he.ManHasClip()) {
    if ((he.IsKickMotion() || he.IsOtherTouchMotion()) && !he.ClipIsMarked() && he.ClipContact() != 0) {
      if (he.ClipContact() < he.ClipFrame()) return false;
      if (int(uint16_t(he.ClipContact() - he.ClipFrame())) < int(tick)) return doubt = true;  // his kick lands first
      if (int(tick) > 0) return false;
    }
    if (place >= n.first_men && action != n.running_action) return false;
    if (he.OwnSide(side) && he.TeamLeavesItsMen()) return false;
    const float his = he.ManTurn(man);
    const uint32_t soon = (tick < n.last_tick + 1 ? tick : n.last_tick) + he.TicksPerSecondWhole() * n.soon_tick_rates;
    // Here and below, a value that is not a number takes PES's side of each test.
    if (his > float(soon) && action != n.running_action) return false;
    if (his > he.TicksPerSecond() * n.soon_s && action != n.running_action) return false;
  }
  if (at_his_turn) {
    if (!he.StandsInTheShotsWay(man, n) && !(he.BallHasFarToGo(n) && he.ComesAcrossTheBall(n))) return false;
  } else {
    if (!he.IsBetweenUs(tick, n) && !(he.ManActionNow() == n.running_action && he.RunsPastMe(tick, n))) return false;
    if (he.IsOnMyLine(tick, n) && he.IsNearerThanHeIs(tick)) return false;
  }
  if (he.HasClipNotCounting(n)) return false;
  return doubt = he.BallIsWithinHisReach(man, tick, at_his_turn, n);
}

template <typename World>
bool ShotIsInDoubt(World& he, int asked_tick, const Numbers& n = {}) {
  he.LooksUpHimself();
  if (he.BoxLine() - n.short_of_box_m > he.AimTowardHisGoal()) return false;
  if (he.AimAcross() > he.HalfWidth()) return false;  // PES tests this one side only
  const float my_turn = he.MyTurn();
  he.KeepsMyTurn(my_turn);
  if (he.SomebodyHasTheBall() && n.low_ball_m > he.BallHeight()) {
    const float first = he.FirstTurn();
    if ((asked_tick < 0 ? my_turn : float(asked_tick)) > first) return true;
  }
  he.ClearsThePoint();
  const bool at_his_turn = asked_tick < 0;
  const uint32_t tick = at_his_turn ? 0 : uint32_t(asked_tick);
  if (at_his_turn) {
    he.TakesThePointAt(my_turn < n.tracked_ticks ? uint32_t(int64_t(my_turn)) : n.last_tick);
  } else {
    he.TakesThePointAt(tick);
    if (he.HeightAt(tick) >= n.too_high_m) return false;
  }
  he.MeasuresTheShot(tick, n);
  bool doubt = false;
  for (int side = 0; side < n.sides; ++side)
    for (int place = 0; place < n.looked_at_per_side; ++place) {
      const int man = he.ManAt(side, place);
      if (uint32_t(man) >= uint32_t(n.sides * n.men_per_side)) break;
      if (man == he.Me()) continue;
      MayTouchIt(he, side, place, man, tick, at_his_turn, n, doubt);
      if (doubt) return true;
    }
  return false;
}

}  // namespace pes::keeper_shot
