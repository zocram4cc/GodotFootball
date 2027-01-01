// Is this opponent doing something with the ball that has to be met, and at what pace does he come (0x140676F40)?
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::opponent_pace {

// World: see pes_adapter.cpp. The answers it writes are the caller's.
template <typename World>
bool Comes(World& he, const Numbers& n = {}) {
  if (!he.IsAnOpponent()) return false;
  he.LooksAtHim();
  bool on_the_ball = false;
  if (he.ClipPhase() != 1) {
    on_the_ball = he.Is6E150() || he.IsTouch();
    if (!on_the_ball) {
      if (he.IsTouch()) {  // PES asks twice; the second answer is the first again
        on_the_ball = he.IsMovedStepByStep();
      } else {
        on_the_ball = he.IsExpected() && !(n.facing_within_deg <= he.OffHisForward());
      }
    }
  }
  bool found = false;
  bool decided = false;
  if (on_the_ball) {
    const uint32_t holder = he.HolderOfTheMoment();
    if (!(he.Is6E0D0() && he.Refuses(holder <= 21))) {
      if (he.ClipContact() != 0 && he.ClipContact() >= he.ClipFrame()) {
        he.JudgesTheTouch();
        found = he.Flag();
        decided = true;
      }
    }
  }
  if (!decided && he.Is6E1C0() && n.ready_near > he.FigureOf(he.Me())) {
    he.JudgesTheReadyOne();
    found = he.Flag();
    decided = true;
  }
  if (!decided) {
    if (!he.Is6E340()) return false;
    if (!(n.waiting_near > he.FigureOf(he.Him()))) return false;
    if (!he.MayWaitForHim()) return false;
    he.TakesHisClipPlace();
    found = true;
  }
  if (!found) return false;

  const float speed = he.SpeedKmh(n.kmh_share);
  if (he.ClipContact() != 0 && he.ClipContact() > he.ClipFrame()) he.TakesTheBallAt(uint32_t(he.ClipContact() - he.ClipFrame()));
  if (he.ClipPhase() == 5 && he.Case() != 1) {
    he.WritesThePace(0.0f);
    return true;
  }
  int gait = he.Gait();
  if (gait == 0) {
    gait = 2;
  } else if (he.ClipContact() == 0 && speed > n.fast_over_kmh) {
    gait = 4;
  }
  float pace = gait == 3 ? n.pace_kmh_3 : gait == 4 ? n.pace_kmh_4 : n.pace_kmh_0;
  if (!(pace * n.slow_share <= speed)) pace += n.slow_adds_kmh;
  if (he.IsNoted()) {
    pace = n.noted_kmh;
  } else if (he.IsWaitedFor()) {
    pace = n.waiting_kmh;
  }
  const uint32_t holder = he.HolderAgain();
  if (he.Case() != 1) {
    if (he.IsTouch()) {
      const float contact = float(he.ClipContact()), frame = float(he.ClipFrame());
      const float from = contact * n.blend_from, to = contact * n.blend_to;
      float share = 0.0f;
      if (from < frame) share = frame < to ? (frame - from) / (to - from) : 1.0f;
      pace = share * n.blend_full * (pace - n.blend_least_kmh) / 100.0f + n.blend_least_kmh;
    }
  } else if (holder > 21) {
    pace *= n.free_ball_share;
  }
  he.WritesThePace(he.PerTick(pace));
  return true;
}

}  // namespace pes::opponent_pace
