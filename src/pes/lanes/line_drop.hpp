// A side's line is pushed back, by up to 5 m, when the ball is near its own penalty area and the man on it faces the way his side attacks.
// Only under two conditions of the match (the words at +0x116C being 1 or +0x1554 being 2, OPEN).
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

// x along the pitch, m, signed as the defending side sees it: `area_line` is its own penalty area's front line (negative).
// `off_degrees` is between the man's facing and his side's way forward; `ball` is the ball's x that way round; `line` the side's line
// now; `least_x` the furthest the pushed line may go back (PES's pitch word at +0, OPEN sign). Returns the x the line may not be beyond.
inline float DroppedLine(float off_degrees, float area_line, float ball, float line, const float& least_x, const Numbers& n = kNumbers) {
  float facing = 1.0f;
  if (n.fully_forward_degrees < off_degrees || std::isunordered(n.fully_forward_degrees, off_degrees))
    facing = off_degrees < n.not_forward_degrees || std::isunordered(off_degrees, n.not_forward_degrees)
                 ? (off_degrees - n.not_forward_degrees) / (n.fully_forward_degrees - n.not_forward_degrees)
                 : 0.0f;
  const float from = area_line - n.line_ramp_m;
  float near = 0.0f;
  if (!(from >= ball)) near = ball < area_line || std::isunordered(ball, area_line) ? (ball - from) / (area_line - from) : 1.0f;
  near *= facing;
  const float drop = near * n.line_drop_m;
  if (line <= area_line || std::isunordered(line, area_line)) return line - drop * n.deep_share;
  const float pushed = line - drop;
  const float held = least_x < pushed ? least_x : pushed;
  return area_line > held ? area_line : held;
}

}  // namespace pes::lanes
