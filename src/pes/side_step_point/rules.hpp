// Which side, and how much the distance along the line counts (0x1405BA100). No address of PES's here.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::side_step_point {

inline float TurnBetween(float record_heading, float input_heading) {
  float turn = record_heading - input_heading;
  if (std::fabs(turn) > 180.0f) turn -= (0.0f > turn ? -1.0f : 1.0f) * 360.0f;
  return turn;
}
inline float SideOf(float turn) { return 0.0f > turn ? -1.0f : 1.0f; }

inline float WeightAlongTheLine(float distance, const Numbers& n = kPes) {
  if (!(n.weight_from < distance)) return 0.0f;
  return distance >= n.weight_full ? 1.0f : (distance - n.weight_from) / n.weight_over;
}

inline bool IsNearTheLine(float weight, bool fast, float squared_from_the_line, const Numbers& n = kPes) {
  const float reach = (fast ? weight * n.weight_when_fast : 0.0f) + n.reach;
  return !(reach * reach <= squared_from_the_line);
}

}  // namespace pes::side_step_point
