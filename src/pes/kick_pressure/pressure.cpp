#include "pressure.hpp"

#include <algorithm>

namespace pes::kick_pressure {
namespace {

float PressureOf(const Opponent& he, float skill_squared) {
  const auto& w = kPes.weights;
  const float doing = he.doing.threat - skill_squared * he.doing.less_for_skill;
  float sum = w.side_and_distance * (he.to_side * he.distance);
  sum = sum + w.facing_and_distance * (he.facing * he.distance);
  sum = sum + w.doing_and_distance * (doing * he.distance);
  sum = sum + w.facing_and_side * (he.facing * he.to_side);
  sum = sum + w.doing_and_side * (doing * he.to_side);
  sum = sum + w.doing_and_facing * (doing * he.facing);
  sum = sum + w.distance * he.distance;
  sum = sum + w.side * he.to_side;
  sum = sum + w.facing * he.facing;
  sum = sum + w.doing * doing;
  sum = sum + w.always;
  return sum * w.of_all;
}

}  // namespace

float PressureOf(std::span<const Opponent> nearest, float skill) {
  float worst = 0;
  for (const Opponent& he : nearest) worst = std::max(worst, PressureOf(he, skill * skill));
  return std::min(worst, 1.0f);
}

}  // namespace pes::kick_pressure
