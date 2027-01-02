// How dangerous is a man of the other side, from 0 to 1? Rules only; pes_adapter.cpp measures.
#pragma once

#include "numbers.hpp"

namespace pes::man_danger {

// A ramp that falls: 1 up to `full`, 0 from `none`.
inline float Falling(float v, Ramp r) {
  if (r.full >= v) return 1;
  return v >= r.none ? 0.f : (v - r.none) / (r.full - r.none);
}
// And one that rises: 0 up to `none`, 1 from `full`.
inline float Rising(float v, Ramp r) {
  if (r.none >= v) return 0;
  return v >= r.full ? 1.f : (v - r.none) / (r.full - r.none);
}

// With somebody on the ball: how near the line he is, or how squarely the holder faces him, both fading with his distance from the ball.
inline float WithAHolder(float from_ball_m, float holder_turned_deg, float at_the_line, const Numbers& n) {
  const float faced = Falling(holder_turned_deg, n.holder_faces_deg);
  const float reach = Falling(from_ball_m, n.ball_reach_m);
  const float line = reach * at_the_line, seen = reach * faced * n.faced_part;
  return line > seen ? line : seen;
}

// With nobody on it: near the ball, and then near the line; away from the line, ahead of a wide ball or goalward of a central one.
inline float Loose(float near_the_ball, float at_the_line, float ball_wide, float goalward, float ahead) {
  if (at_the_line != 0) return at_the_line * near_the_ball;
  return near_the_ball * (ball_wide != 0 ? ahead : goalward);
}

}  // namespace pes::man_danger
