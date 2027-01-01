// Is a man's word from his side over? Rules only; pes_adapter.cpp answers from PES's match.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::word_over {

template <typename Him>
bool IsHisWordOver(Him& he, const Numbers& n) {
  const int32_t word = he.Word();
  if (uint32_t(word) < uint32_t(n.first_real) || word == n.word_47) return true;
  he.Looks();
  if (he.IsClearOfTheLine() && he.SaysItIsOver()) return true;
  if (he.IsTheBallBeyondTheFarLine()) return true;
  if (word == n.word_34 && he.IsHeNearTheirLine(n.behind_line_m)) return true;
  const float ball = he.SquaredToTheBall();
  if (n.ball_near_squared > ball && he.IsAnOpponentBySide() && n.ball_at_him_squared > ball) return true;
  if (he.Argument() == n.event_31 && he.HasNothingLeft()) return true;
  const uint32_t age = he.TicksSinceGiven();
  uint32_t most = he.Ticks(n.lasts_s);
  if (he.IsTheBallShortOfHisLine() && word == n.word_34) most = he.TicksASecond() * n.lasts_long_s;
  return age > most;
}

}  // namespace pes::word_over
