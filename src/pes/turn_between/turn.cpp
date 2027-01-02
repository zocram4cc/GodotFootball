#include "turn.hpp"

#include <cmath>

namespace pes::turn_between {

float ShortTurn_deg(float from, float to, const Numbers& numbers) {
  const float turn = to - from;
  if (!(std::fabs(turn) > numbers.half_turn_deg)) return turn;
  return turn - (0.0f <= turn ? 1.0f : -1.0f) * numbers.turn_deg;
}

}  // namespace pes::turn_between
