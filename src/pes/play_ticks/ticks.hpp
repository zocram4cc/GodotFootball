// When a man plays the ball: ticks from now.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::play_ticks {

template <typename He>
uint32_t TicksBeforeHePlaysIt(He& he, const Numbers& n = kPes) {
  const float rate = he.TicksPerSecondAsNumber();
  (void)rate;  // PES asks it here and again below
  const float squared = he.SquaredFromTheTarget();
  float seconds = n.near_s;
  // !(>): a distance that is not a number takes the far guess, as in PES.
  if (!(n.near_squared_m2 > squared)) seconds = !(n.far_squared_m2 > squared) ? n.far_s : n.between_s;
  const uint32_t guess = uint8_t(uint64_t(he.TicksPerSecondAsNumber() * seconds + n.rounding));
  if (!he.IsAPlayer()) return guess;
  const int motion = he.MotionKind();
  if (uint32_t(motion) > uint32_t(n.highest_motion) || !((n.striking_motions >> (motion & 63)) & 1)) return guess;
  const int32_t left = he.ContactFrame() - he.Frame();
  return left < 0 ? 0 : uint32_t(left);
}

}  // namespace pes::play_ticks
