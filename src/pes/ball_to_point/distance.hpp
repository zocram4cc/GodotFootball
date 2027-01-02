// 0x140A4C580: how far the ball is from the spot the analysis keeps (asked by 0x1409243F0).
#pragma once
#include <cmath>

#include "../carrier_memory.hpp"

namespace pes::ball_to_point {

inline float OverTheGround(const carrier::Vec3& spot, const carrier::Vec3& ball) {
  const float dx = spot.x - ball.x, dz = spot.z - ball.z;
  return std::sqrt(dz * dz + dx * dx);
}

}  // namespace pes::ball_to_point
