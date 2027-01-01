// PES 0x140A6BA90 (asked by 0x14044CE80; INF: a stretch of ticks allowed near the end of a period): by what is going on, times the
// period's factor, times the ticks of a second, over 60.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::clock_allowance {

// Near the end of a period with the match held (19), or whenever one of the sides asks.
template <class Match>
uint16_t Amount(Match& match, bool near_the_end, bool asked) {
  if (match.IsMode1() && match.IsHeld19()) return kNumbers.three;
  if (!near_the_end) return kNumbers.nothing;
  if (asked) return kNumbers.three;
  switch (match.Phase()) {
    case 3: return kNumbers.five;
    case 4:
      switch (match.Restart()) {
        case 2: return kNumbers.one;
        case 3:
        case 4: return kNumbers.three;
        default: return kNumbers.nothing;
      }
    case 5: return uint16_t((match.Restart() == 6) + 3);
    default: return kNumbers.nothing;
  }
}

template <class Match>
uint16_t Allowance(Match& match) {
  const int period = match.Period();
  const bool extra = period == 5 || period == 7;
  const bool asked = match.DoesASideAsk();
  bool near_the_end = false;
  if (kNumbers.clock_below > match.Clock() && match.TimeLeft() > 0.f) {
    const float left = match.TimeLeft();
    if (match.Limit(extra) > left) {
      const int now = match.Period();
      if (now == 1 || now == 3 || now == 5 || now == 7) near_the_end = match.IsHeld19();
      if (asked) near_the_end = true;
    }
  }
  uint16_t amount = Amount(match, near_the_end, asked);
  switch (match.Period()) {
    case 1: amount = uint16_t(amount * kNumbers.first_half); break;
    case 3: amount = uint16_t(amount * kNumbers.second_half); break;
    case 5:
    case 7: amount = uint16_t(amount * kNumbers.extra_halves); break;
    default: break;
  }
  const uint16_t ticks = uint16_t(match.TicksPerSecond());
  return uint16_t(uint16_t(uint32_t(amount) * ticks) / kNumbers.divided_by);
}

}  // namespace pes::clock_allowance
