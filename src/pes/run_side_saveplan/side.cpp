#include "side.hpp"

#include <cmath>

namespace pes::run_side {

bool IsOutsideTheCarrier(float mine, float carriers, float end, const Numbers& n) {
  const float me = float(std::abs(double(mine)));
  if (float(std::abs(double(carriers))) > me) return false;
  if (n.across_apart > float(std::abs(double(mine - carriers)))) return false;
  return !(me > end - n.inside_end);
}

bool RunsOnHisOwnSide(float mine, float turned_side) { return mine > 0.0f ? !(0.0f > turned_side) : !(turned_side > 0.0f); }

float Wrapped(float degrees) {
  constexpr float kTurn = 360;
  if (0.0f > degrees) return degrees + kTurn;
  return degrees >= kTurn ? degrees - kTurn : degrees;
}

}  // namespace pes::run_side
