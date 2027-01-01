// The geometry the searches judge a man by. No address of PES's here.
#pragma once
#include <cmath>

#include "../team_shape.hpp"
#include "numbers.hpp"

namespace pes::chance_search {

using shape::Vec3;

// PES's sign: -1 only for a number below nothing.
inline float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

// Distance squared on the ground.
inline float GroundSquared(const Vec3& a, const Vec3& b) {
  const float z = a.z - b.z, x = a.x - b.x;
  return z * z + x * x;
}

// Brought into a turn, once.
inline float WrappedOnce(float degrees) {
  if (0.0f > degrees) return degrees + 360.0f;
  if (!(degrees < 360.0f)) return degrees - 360.0f;
  return degrees;
}

// How far the ball's depth has come: 0 up to `from`, 1 from `full`. Both are depths ahead (metres from the centre line).
inline float DepthRamp(float depth, float from, float full) {
  if (from >= depth) return 0.0f;
  if (depth >= full) return 1.0f;
  return (depth - from) / (full - from);
}

// The outside man's ball: the nearer their goal line it is, the farther in from the touchline it may be, but not right in the middle.
inline bool BallOutWideEnough(float halfLength, float halfWidth, float ballDepth, float ballZ) {
  const float deep = DepthRamp(ballDepth, halfLength - kNumbers.outside_depth_from_m, halfLength - kNumbers.outside_depth_full_m);
  return !(halfWidth - deep * kNumbers.outside_ball_wide_m > std::fabs(ballZ));
}

// He is on the touchline side of the ball: the ball lies from him the way the middle does.
inline bool OutsideTheBall(const Vec3& he, const Vec3& ball) { return Sign(0.0f - he.z) == Sign(ball.z - he.z); }

}  // namespace pes::chance_search
