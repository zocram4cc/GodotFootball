// May a kind of thought (shoot, pass, dribble, ...) be thought now: the rules, each named after what it tests.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::kind_gate {

// Seconds to whole frames, rounded.
inline uint32_t Frames(float per_second, float seconds) { return uint32_t(int64_t(per_second * seconds + 0.5f)); }

inline bool IsFreeOfTheWindow(int kind) { return kind == kNumbers.free_kind_a || kind == kNumbers.free_kind_b; }

// An event of kind 1, 2, 3 or 16 whose word at +0x40 is 3 or 4 (a sub-state of a pass, INF), or whose byte at +0x45 is set, shuts kinds 0 and 1.
inline bool EventLetsShoot(int32_t event, int32_t state, uint8_t marked, bool plain) {
  if (!(uint32_t(event - 1) <= 2 || event == 16)) return plain;
  if (state >= 3 && state <= 4) return false;
  return marked == 0 && plain;
}

// He is about to touch the ball: too late to pass.
inline bool TouchTooSoon(uint16_t frame, uint16_t touch, uint32_t soon) { return touch != 0 && touch > frame && uint32_t(touch) - uint32_t(frame) <= soon; }

// The bearing from me to him, from the bearing from him to me.
inline float Opposite(float bearing) {
  float back = bearing + 180.f;
  if (0.f > back) return back + 360.f;
  if (!(back < 360.f)) back -= 360.f;
  return back;
}

// The ball is still below the height up to which this player passes it: only at or above it is the pass looked at further.
inline bool BallBelowHisHeight(uint8_t gift, float height) { return float(gift) / kNumbers.height_divisor > height; }

}  // namespace pes::kind_gate
