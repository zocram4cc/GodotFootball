// What an unordered comparison does is PES's.
#include "rules.hpp"

#include <cmath>

namespace pes::recent_forward {

bool Forward(float bearing_deg, float ahead_deg) {
  float turn = bearing_deg - ahead_deg;
  if (std::fabs(turn) > 180.0f) turn -= (turn < 0.0f ? -1.0f : 1.0f) * 360.0f;
  return !(std::fabs(turn) > kNumbers.forward_deg);
}

}  // namespace pes::recent_forward
