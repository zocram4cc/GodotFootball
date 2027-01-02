#include "around.hpp"

#include <cmath>

namespace pes::men_around_ball {

bool GivesTheLine(float his_up, float ball_up, float direction, const Numbers& n) {
  return !(direction * his_up > (ball_up - direction * n.defender_behind) * direction);
}

float Line(float defender_up, float ball_up, float direction, const Numbers& n) {
  const float least = ball_up - direction * n.line_behind;
  return direction * defender_up > least * direction ? defender_up : least;
}

bool Counts(float up, float across, float ball_up, float ball_across, float line, float direction, const Numbers& n) {
  if (!(up * direction > (ball_up - direction * n.at_ball) * direction)) {
    if (!(up * direction > (direction * 0.0f + line) * direction)) return false;
  }
  if (!(up * direction > (ball_up - direction * n.at_most_behind) * direction)) return false;
  return !(float(std::abs(double(across - ball_across))) > n.across);
}

}  // namespace pes::men_around_ball
