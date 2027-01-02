// Where the line from one spot to another enters and leaves the round of a man (or of a spot). The answers are fractions of
// the way from `from` to `to`; they are not held to 0..1.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::line_circle {

struct Point {
  float x, y, z;
};

// -> how many: 0, 1 (it touches) or 2. PES measures the way's length flat (x, z) but the rest with the height, and so do we.
inline int Crossings(float& enters, float& leaves, const Point& from, const Point& to, const Point& of, float radius, const Numbers& n) {
  const float back = from.x - to.x, back_z = from.z - to.z;
  const float length = back_z * back_z + back * back;
  if (length == 0.f) return 0;
  const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
  const float ox = from.x - of.x, oy = from.y - of.y, oz = from.z - of.z;
  const float along = dy * oy + dx * ox + dz * oz;
  const float outside = oy * oy + ox * ox + oz * oz - radius * radius;
  const float inside_root = along * along - outside * length;
  if (n.touches > std::fabs(inside_root)) {
    const float at = -(along / length);
    leaves = at;
    enters = at;
    return 1;
  }
  if (!(inside_root > 0.f)) return 0;
  const float root = std::sqrt(inside_root);
  enters = (-along - root) / length;
  leaves = (root - along) / length;
  return 2;
}

}  // namespace pes::line_circle
