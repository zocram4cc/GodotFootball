#include "line.hpp"

namespace pes::furthest_line {

float FurtherOfBallAnd(float spot, float ball, float direction) { return ball * direction > direction * spot ? ball : spot; }

float WithSecond(float line, float spot, float ball, float direction) {
  const float ball_along = ball * direction, spot_along = direction * spot;
  if (ball_along > spot_along && ball_along > direction * line) return ball;
  return spot_along > direction * line ? spot : line;
}

}  // namespace pes::furthest_line
