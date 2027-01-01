// The geometry of the spot search. No address of PES's here.
#pragma once
#include <cmath>

#include "../team_shape.hpp"
#include "numbers.hpp"

namespace pes::run_spot {

using shape::Vec3;

inline constexpr float kTurn_rad = 6.2831855f, kDegreesPerRadian = 57.295776f;

inline float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

inline float WrappedOnce(float degrees) {
  if (0.0f > degrees) return degrees + 360.0f;
  if (!(degrees < 360.0f)) return degrees - 360.0f;
  return degrees;
}

inline float GroundSpeed(const Vec3& v) { return v.z * v.z + v.x * v.x; }  // squared

// The room round a spot, as PES hands it on: middle and widths.
struct Box {
  float x, y, z, width, depth;
};

// From three metres behind him to the line `deep` ahead, and three to each side of the spot.
inline Box RoomRound(float forward, float heX, float deep, float z) {
  const float end = forward * deep, back = forward * kNumbers.box_half_m;
  const float high = z + kNumbers.box_half_m, low = z - kNumbers.box_half_m;
  const float start = heX - back;
  return {(end - start) * 0.5f + start, 0.0f, (low - high) * 0.5f + high, std::fabs(start - end), std::fabs(high - low)};
}

inline bool Inside(const Box& box, const Vec3& p) {
  const float halfWidth = box.width * 0.5f, left = box.x - halfWidth;
  if (!(p.x > left) || !(box.x + halfWidth > p.x)) return false;
  const float halfDepth = box.depth * 0.5f;
  return p.z > box.z - halfDepth && box.z + halfDepth > p.z;
}

}  // namespace pes::run_spot
