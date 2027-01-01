// The ramps of the line's depth. No address of PES's here.
#pragma once

namespace pes::line_depth {

// 1 while the upper end has not been passed, 0 from the lower end on, in between the share as PES takes it.
inline float BallNearShare(float ball, float low, float high) {
  if (!(high < ball)) return 1.0f;
  if (!(ball < low)) return 0.0f;
  return (ball - low) / (high - low);
}

// 0 up to `from`, 1 from `to`.
inline float Rising(float value, float from, float to) {
  if (from >= value) return 0.0f;
  if (!(value < to)) return 1.0f;
  return (value - from) / (to - from);
}

// 1 within `inner` of the middle, 0 from `outer` on.
inline float InBox(float wide, float inner, float outer) {
  if (!(inner < wide)) return 1.0f;
  if (!(wide < outer)) return 0.0f;
  return (wide - outer) / (inner - outer);
}

}  // namespace pes::line_depth
