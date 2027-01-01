// Is a ball 1.5 m up going towards the place of the side's direction (0x14062FE40)? Never when PES's second argument is set.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::ball_goalward {

// World: BallHeight(), BallUnknown04(), AsksTheWayOfTheSide(), WayOfTheBall(), SidesWay().
template <typename World>
bool IsGoingThatWay(World& he, const Numbers& n = {}) {
  if (n.height_at_least_m > he.BallHeight()) return false;
  if (n.unknown04_at_most > he.BallUnknown04()) return false;
  he.AsksTheWayOfTheSide();
  float ball = he.WayOfTheBall();
  if (0.0f > ball) ball += 360.0f;
  else if (ball >= 360.0f) ball += -360.0f;
  float off = he.SidesWay() - ball;
  if (std::fabs(off) > 180.0f) off -= (0.0f <= off ? 1.0f : -1.0f) * 360.0f;
  return !(std::fabs(off) > n.within_deg);
}

}  // namespace pes::ball_goalward
