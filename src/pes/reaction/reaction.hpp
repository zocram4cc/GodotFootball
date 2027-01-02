// Is a man's level settled at once, before the ordinary judging (alertness)? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::reaction {

// True: settled; `man.Give` may have written the level, and where it did not, the caller's stays.
template <typename Man>
bool SettlesAtOnce(Man& man, const Numbers& n) {
  if (man.IsNotHeldByAPad() && man.HasHisSideTheThing()) {  // INF
    const int level = man.Count();
    man.Give(level);
    if (level == n.move_4) man.Give(n.becomes);
    return true;
  }
  if (man.MoveIsOne()) return true;
  // only just after a ball hit hard by the other side
  if (man.TicksSinceTheEvent() >= man.TicksASecond() * n.event_within_percent / 100) return false;
  if (!(man.BallSpeedSquared() > n.ball_fast_squared)) return false;
  if (man.IsHitByHisSide()) return false;
  if (!man.IsHisMoveOneThatReacts()) {
    man.Give(0);
    return true;
  }
  if (man.IsTheAskedMoveOneThatPoints()) {
    const int asked = man.AskedLevel();
    man.Give(asked);
    if (asked != 0 && n.already_heading_deg > man.DegreesFromTheAskedWay()) return true;
  }
  const int kind = man.Kind();
  if (kind == 1 || kind == 5) man.Give(0);
  else if (kind > 1 && kind <= 4) man.Give(man.Count());
  return true;
}

}  // namespace pes::reaction
