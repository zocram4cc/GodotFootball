// PES 0x1406B8E40 (asked by 0x1421066D0), the part that reckons: from the kind of a movement, two numbers and for kind 7 a third.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::move_pace {

inline float Length(float x, float y, float z) { return std::sqrt(y * y + x * x + z * z); }

// Kinds 1, 2 and 17 take the object's own vector; kind 0 its speed; the rest what the asker's object has set.
template <class Move>
void Reckon(Move& move, uint8_t kind) {
  if (kind == 0) {
    move.LookAtItsVector();
    const float t = move.TicksPerSecond();
    const float kmh = t * kNumbers.km_per_h_per_tick * kNumbers.km_per_h_per_tick / kNumbers.thousand * move.VectorLength();
    float share = 0.f;
    if (!(kNumbers.slow_kmh >= kmh)) share = !(kmh >= kNumbers.fast_kmh) ? (kmh - kNumbers.slow_kmh) / kNumbers.kmh_span : 1.f;
    move.SetFirst(share + share);
    const float again = move.TicksPerSecond();
    move.SetSecond(kNumbers.ticks_share / again * share);
    return;
  }
  if (kind == 1 || kind == 2 || kind == 17) {
    move.LookAtItsVector();
    move.SetFirst(move.VectorLength());
    move.SetSecond(1.f / move.TicksPerSecond());
    return;
  }
  move.SetFirst(move.SetValueA());
  move.SetSecond(move.SetValueB());
  if (kind == 6 || kind == 8) {
    const float whole = move.Whole();
    if (whole != 0.f || whole != whole) {
      const float done = move.Done() / whole;
      const float left = 1.f - (1.f < done ? 1.f : done);
      move.SetFirst(left * move.SetValueA());
      move.SetSecond(left * move.SetValueB());
    } else {
      move.SetFirst(0.f);
      move.SetSecond(0.f);
    }
  }
  move.AddNothing();  // PES adds 0, which turns -0 into 0
  if (kind == 7) move.SetThird();
}

}  // namespace pes::move_pace
