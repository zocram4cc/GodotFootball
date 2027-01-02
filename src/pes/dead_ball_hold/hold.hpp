// Whether a man is still held by the dead ball although play may already run (PES's rules). No address of PES's here.
#pragma once

namespace pes::dead_ball_hold {

struct Numbers {
  int named_for_s = 5;          // so long the side's analysis keeps him named
  float soon_s = 1.5f;          // the first of PES's two times must be under this (OPEN what it times)
  float near_under = 10;        // the second number must be under this (OPEN unit)
};

inline constexpr Numbers kPes;

template <class Man>
bool IsStillHeld(Man& he, const Numbers& n = kPes) {
  const bool stopped = he.IsPlayStopped();
  if (!he.IsTheNamedManStill(n.named_for_s)) return stopped;
  if (!he.SceneRuns() && he.SceneNumber() == 0) return stopped;
  const bool first_is_soon = he.FirstTimeIsUnder(n.soon_s);
  const bool second_is_near = he.SecondNumberIsUnder(n.near_under);
  const bool held = first_is_soon || second_is_near || stopped;
  if (he.EitherOfTwoSideTests()) return held;  // OPEN what 0x140A4C680 and 0x140A4C6B0 test
  if (he.SceneRuns()) return true;
  if (!he.IsInSideState(3) && !he.IsInSideState(4)) return stopped;
  return he.TheEventForbidsIt() ? stopped : held;
}

}  // namespace pes::dead_ball_hold
