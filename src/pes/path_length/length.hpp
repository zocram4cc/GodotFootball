// How far it still is: from where he stands, through every point of his way that is left, on the ground.
#pragma once
#include <cmath>
#include <cstdint>

namespace pes::path_length {

template <typename Point, typename PointAt>
float LengthOfTheWayLeft(const Point& from, uint32_t next, uint32_t count, PointAt point) {
  float length = 0, x = 0, z = 0;
  for (uint32_t i = next; i < count; ++i) {
    const float was_x = i == next ? from.x : x, was_z = i == next ? from.z : z;
    const Point& to = point(i);
    x = to.x;
    z = to.z;
    const float dx = was_x - x, dz = was_z - z;
    length += std::sqrt(dz * dz + dx * dx);
  }
  return length;
}

}  // namespace pes::path_length
