// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::goes_near_ball {

bool NearTheBall(float dx, float dz) { return !(dz * dz + dx * dx > kNumbers.near_ball_m2); }

bool Running(float speed, float frames_a_second) { return !(kNumbers.running_m / (frames_a_second * kNumbers.running_margin) > speed); }

bool TurnedOff(float turn_deg) {
  const float turn = std::fabs(turn_deg);
  return turn > kNumbers.turned_deg;
}

bool InsideWidth(float z, float width_figure_m) { return !(std::fabs(z) > width_figure_m + kNumbers.beyond_width_m); }

}  // namespace pes::goes_near_ball
