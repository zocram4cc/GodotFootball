// Has he the whole way ahead to himself? (0x140645BA0 asks.) He moves within 75 degrees of his team's heading, is 2 m or more inside the touchline and
// not past a line of the pitch by more than 1 m, is 3 m or more across the pitch from the ball and not past it by more than 1 m (0x140A4C720), nobody is in the cone of 80 degrees and 100 m ahead of him
// or towards where he moves, and nobody within 3.7 m in the half circle ahead.
#pragma once
#include <cmath>

namespace pes::support_place {

struct OpenWay {
  static constexpr int kKindAlwaysAsked = 38;  // of the team's table of run kinds; others pass only if 0x1405A4790 holds
  static constexpr float kInsideTouchline = 2.0f, kMostOffHeading = 75.0f, kPastLine = 1.0f, kAcrossFromBall = 3.0f;
  static constexpr float kFarConeDegrees = 80.0f, kFarConeMetres = 100.0f, kNearConeDegrees = 175.0f, kNearConeMetres = 3.7f;
};

}  // namespace pes::support_place
