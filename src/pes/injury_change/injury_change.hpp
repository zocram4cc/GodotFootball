// Is a man to be taken off because he is hurt? Rules only; pes_adapter.cpp asks PES and gives its order. One man at a time.
#pragma once

#include "numbers.hpp"

namespace pes::injury_change {

inline constexpr int kNoMan = 0xFF;

template <typename Side>
void ChangeTheFirstHurt(Side& side, const Numbers& n) {
  if (!side.MayChange()) return;
  for (int nth = 0; nth < 11; ++nth) {
    if (!side.IsHurt(nth)) continue;
    const int level = side.HowBadly(nth);
    if (!side.IsOnThePitch(nth) || level <= n.bad_enough) continue;
    const int in = side.FindsAManFor(nth, n.why);
    if (in != kNoMan) side.Change(in, nth, n.why);
    return;
  }
}

}  // namespace pes::injury_change
