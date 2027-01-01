#include "side.hpp"

#include <cmath>

namespace pes::man_ahead_side {

void AnswerWhichSide(Asks& ask, const Numbers& numbers) {
  if (ask.Order() == numbers.order && ask.Byte288() != numbers.but_with_byte) return;
  if (std::fabs(ask.MyZ()) > numbers.most_from_middle_m || !ask.ThereIsTheMan()) return;
  if (std::fabs(ask.OffTheHeading_deg()) > numbers.most_off_heading_deg) return;
  const float his_side = 0.0f <= ask.HisZ() - ask.MyZ() ? 1.0f : -1.0f;
  const float ball_side = 0.0f > ask.BallZ() - ask.MyZ() ? -1.0f : 1.0f;
  ask.Answer(his_side == ball_side ? numbers.same_side : numbers.other_side);
}

}  // namespace pes::man_ahead_side
