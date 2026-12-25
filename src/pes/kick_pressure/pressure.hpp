// How much the opponents near him hamper a kick.
#pragma once
#include <span>

#include "numbers.hpp"

namespace pes::kick_pressure {

struct Opponent {
  float distance;  // metres
  float to_side;   // degrees between the way to him and the way of the ball
  float facing;    // degrees between where he and the kicker face
  Numbers::Doing doing;
};

// 0 to 1, the worst of them.
float PressureOf(std::span<const Opponent> nearest, float skill);

}  // namespace pes::kick_pressure
