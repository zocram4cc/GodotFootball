// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::cover_code {

static bool Below(float a, float b) { return a < b || std::isunordered(a, b); }

int BallStretch(float ball_x, float forward, float first, float second, float third) {
  const float ball = ball_x * forward;
  if (!Below(ball, forward * first)) return 0;
  if (!Below(ball, forward * second)) return 1;
  return Below(ball, forward * third) ? 3 : 2;
}

bool TooFarPast(float man_forward, float ball_forward) { return std::fabs(man_forward - ball_forward) > kNumbers.last_man_level_m; }

float LineMargin(bool flag) { return (flag ? 0.0f : kNumbers.line_margin_without_flag_m) + kNumbers.line_margin_m; }

}  // namespace pes::cover_code
