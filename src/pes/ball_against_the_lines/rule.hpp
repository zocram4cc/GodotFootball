// A yes or no of the defence about the ball and a side's lines (0x1406309A0): yes while the ball is not yet at the line, or
// nobody is free goalward of it, or it is already deep.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::ball_against_the_lines {

// `end` is the sign of x at the side's own goal. `He` answers about the ball and the lines.
template <class He>
bool Is(He& he, const Numbers& n) {
  if (!he.IsAsked() || he.State() == n.excluded) return false;
  he.Look();
  const float end = he.End(), line = he.Line(), ball = he.BallX();
  if (ball * end > 0.f && he.LineAllows(line, n.past_line_m)) return false;
  if (he.State() == n.checks_second_line && he.LineAllows(he.SecondLine(), n.second_line_m)) return false;
  if (!he.LineAllows(line, n.near_line_m)) return true;
  const float to_line = std::fabs(he.BallX() - line);
  if (he.Free(to_line + n.way_more_m, n.way_deg) == 0) return true;
  return n.deep_inside_m - he.FieldAt18() > end * he.BallX();
}

}  // namespace pes::ball_against_the_lines
