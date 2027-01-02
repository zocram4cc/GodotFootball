// The way from the ball to a place, degrees from 0 to 360; 0 for the ball's own spot.
#pragma once
#include "rules.hpp"

namespace pes::stop_first {

inline float WayFromTheBall(Match& match, const Vec3& place, const Vec3& ball) {
  if (place.z == ball.z && place.x == ball.x) return 0;
  float way = match.Atan2(place.x - ball.x, place.z - ball.z);
  if (0.0f > way) way += 6.2831854820251465f;
  return way * 57.2957763671875f;
}

}  // namespace pes::stop_first
