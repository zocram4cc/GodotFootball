// The ball is on its way: is there a tick of its flight at which the goalkeeper takes it in his own area? Rules only; pes_adapter.cpp answers from
// PES's match. PES goes through the ticks in order and lets three questions of its own (still translated) judge each one it does not skip.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::box_claim {

struct Ball {
  float x, y, z;
};

// False: nothing for him. `he.Found()` is the tick PES's questions have written for the caller.
template <typename Keeper>
bool LooksForATickToTakeIt(Keeper& he, const Numbers& n) {
  bool nothing_yet = true;
  uint32_t first_near = 0;
  int i = he.FirstStep();
  if (i >= he.Steps()) return false;
  do {
    const uint32_t tick = uint32_t(i) + he.Now();
    he.Tick() = tick;
    if (int32_t(tick) >= n.ticks_most) break;
    const Ball* ball = he.BallAt(tick);
    if (he.BoxLine() + n.inside_area_m > std::fabs(ball->x)) continue;
    if (std::fabs(ball->z) > he.BoxHalfWidth() - n.inside_area_m) continue;
    if (std::fabs(ball->x) > he.HalfLength()) break;
    if (ball->y > he.Highest() || he.Lowest() > ball->y) continue;
    he.TakesABearingOn(ball->x, ball->z);
    uint8_t kind = 0;
    if (!he.IsWorthALook(kind)) {
      if (he.IsSettled()) break;
      continue;
    }
    if (!he.WasNear() && he.IsNear(tick)) {
      if (!he.WasNear()) first_near = tick;
      he.MarkNear();
      if (he.LastEventKind() != n.event_exempt) {
        if (!nothing_yet) {
          if (he.Found() >= 0) return true;
        } else if (tick >= he.TicksASecond() * n.early_parts_of_8 >> 3 || tick - first_near >= he.TicksASecond() / n.since_first_parts ||
                   !(ball->y > he.Height(2))) {
          he.MarkNear();
          return false;
        }
      }
    }
    const Ball* there = he.BallAt(tick);
    int met = 0;
    if (kind == 1 && he.IsAnOpponentThere(there, tick, n.dive_kind)) met = 1;
    if (he.IsAnOpponentThere(there, tick, n.take_kind)) met += 2;
    if (met == 3 || !he.Takes(nothing_yet, kind, uint8_t(met))) {
      if (he.IsSettled()) return false;
      continue;
    }
    if (he.IsSettled()) break;
  } while (++i < he.Steps());
  return !nothing_yet;
}

}  // namespace pes::box_claim
