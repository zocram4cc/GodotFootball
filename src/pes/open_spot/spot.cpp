#include "spot.hpp"

namespace pes::open_spot {

bool SameSide(float one, float other) { return (0.0f > one ? -1.0f : 1.0f) == (0.0f > other ? -1.0f : 1.0f); }

float Squared(float across, float up) { return up * up + across * across; }

float Way(int direction, int nth, const Numbers& numbers) {
  const float first = direction > 0 ? numbers.first_way : numbers.first_way + numbers.back;
  return first + float(nth) * numbers.way_step;
}

float Wrapped(float degrees) {
  constexpr float kTurn = 360;
  if (0.0f > degrees) return degrees + kTurn;
  return degrees >= kTurn ? degrees - kTurn : degrees;
}

float LineGive(float ball_across, const Numbers& n) {
  float part = 1;
  if (!(n.level >= ball_across)) part = ball_across >= n.apart ? 0.0f : (ball_across - n.apart) / (n.level - n.apart);
  return part * n.line_give + n.line_slack;
}

}  // namespace pes::open_spot
