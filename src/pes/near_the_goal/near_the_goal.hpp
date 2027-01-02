// Is a man within 25 m of the goal (PES's ranking by it), with the ball not past PES's line for it? Rules only; pes_adapter.cpp answers.
#pragma once

#include "numbers.hpp"

namespace pes::near_the_goal {

template <typename Him>
bool Is(Him& he, bool strictly, const Numbers& n) {
  const float limit = he.LineForTheBall(), less = strictly ? n.strict_m : 0, ball = he.BallUp();
  if (ball > 0 && ball > limit - less) return false;
  return !(he.FromTheGoal() > n.within_m);
}

}  // namespace pes::near_the_goal
