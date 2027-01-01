// Does the place a man makes for lie to the side of the first of two places, rather than the second? Rules only; pes_adapter.cpp measures.
#pragma once

#include "numbers.hpp"

namespace pes::run_side {

// Yes also for every man his side has not given one of the words 29 to 31 in state 1. Running on towards the line, by the directions from him;
// else by how far across the pitch.
template <typename Him>
bool LeansToTheFirst(Him& he, const Numbers& n) {
  if (!he.HasTheWord(n.word_first, n.word_last) || !he.IsInStateOne()) return true;
  if (he.IsTheBallOnAFlank(n.ball_flank_m)) return true;
  he.LooksAhead(n.ahead_s);
  if (n.onward_deg > he.DegreesOffTheAttack() && !he.IsAtTheLine(n.line_m)) return he.IsTheFirstNearerByDirection();
  return he.AcrossToTheSecond() >= he.AcrossToTheFirst();
}

}  // namespace pes::run_side
