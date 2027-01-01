#include "run.hpp"

#include <cmath>

namespace pes::on_their_line {

float Wrapped(float degrees) {
  constexpr float kTurn = 360;
  if (0.0f > degrees) return degrees + kTurn;
  return degrees >= kTurn ? degrees - kTurn : degrees;
}

float Off(float from, float to) {
  constexpr float kTurn = 360, kHalf = 180;
  const float a = Wrapped(from);
  float d = Wrapped(to) - a;
  if (float(std::abs(double(d))) > kHalf) d -= (0.0f > d ? -1.0f : 1.0f) * kTurn;
  return float(std::abs(double(d)));
}

Lanes LanesFor(unsigned char own, bool ball_is_below, const Numbers& n) {
  if (ball_is_below) {  // he is further across than the ball
    const auto last = static_cast<unsigned char>(own + n.lanes_towards_ball);
    return {own, last > n.last_lane ? static_cast<unsigned char>(n.last_lane) : last};
  }
  return {static_cast<unsigned char>(own > n.lanes_towards_ball ? own - n.lanes_towards_ball : 0), own};
}

bool IsBetter(float off, int rank, float best_off, int best_rank, const Numbers& n) { return n.straight > off ? rank > best_rank : best_off > off; }

}  // namespace pes::on_their_line
