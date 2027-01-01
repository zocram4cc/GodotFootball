// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::ball_meet {

int Start(int remembered) {
  const int next = int(uint32_t(remembered) + 1);
  if (next > kNumbers.most_start) return kNumbers.most_start;
  return next < 1 ? 1 : next;
}

bool WithinRun(float d2, int frame, float speed_m) {
  float round = float(frame) * speed_m;
  round += kNumbers.reach_round_m;
  round += kNumbers.reach_more_m;
  round *= round;
  return d2 < round || std::isunordered(d2, round);
}

bool ComesBack(float from_deg, float to_deg) {
  float turn = from_deg - to_deg;
  if (std::fabs(turn) > 180.0f) turn -= (turn < 0.0f ? -1.0f : 1.0f) * 360.0f;
  return std::fabs(turn) > kNumbers.turn_round_deg;
}

bool NearAGoal(float x, float z, float half_length_m) {
  const float dx = x - half_length_m;
  if (kNumbers.near_goal_m2 > z * z + dx * dx) return true;
  const float other = x - -half_length_m;
  const float d2 = z * z + other * other;
  return !(kNumbers.near_goal_m2 <= d2 || std::isnan(d2));
}

}  // namespace pes::ball_meet
