// For a wide place with the ball deep in the half ahead: a man outside the area's width, not more than 5 m further out than the ball and on
// its side, is only let through within 8 m of the ball. Everybody else is (asked by 0x140664EE0).
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// W answers from PES: area_half_width(), area_line_x() (m), direction() (of the man's side), ball(), position() (of the man; m).
template <typename W>
bool NotHeldBack(W& w, const float* target, const Numbers& n = kNumbers) {
  const float half = w.area_half_width(), across = std::fabs(target[2]);
  if (!(half <= across || std::isunordered(half, across))) return true;
  const int8_t direction = w.direction();
  const float along = float(direction) * w.ball()[0], line = w.area_line_x();
  if (!(line <= along || std::isunordered(line, along))) return true;
  const float* position = w.position();
  const float ball_z = w.ball()[2], out = std::fabs(position[2]);
  if (out > std::fabs(ball_z) + n.outer_than_ball_m) return true;
  const float his_side = 0.0f <= position[2] || std::isunordered(0.0f, position[2]) ? 1.0f : -1.0f;
  const float ball_side = 0.0f > ball_z ? -1.0f : 1.0f;
  if (his_side != ball_side) return true;
  if (out > half) return true;
  const float dz = position[2] - ball_z, dx = position[0] - w.ball()[0];
  return n.let_through_m2 > dz * dz + dx * dx;
}

}  // namespace pes::lanes
