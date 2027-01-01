// Where somebody is after some ticks, running at a steady pace from a place through the points of a path. Past the last point he runs on in
// the direction of its last stretch, unless told to stop there.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

struct Path {               // as PES lays it out
  uint8_t unknown0[3];      // OPEN
  uint8_t next;             // the first point still ahead
  uint8_t count;            // points
  uint8_t unknown5[0x13];   // OPEN
  float points[1][3];       // m
};

// W answers from PES: ticks_per_second(), angle_of(dx, dz) (radians), move(metres) (moves `point` on `heading_deg`), truncate(x) (as the
// processor cuts a float to an integer).
// `point` is the place reached, kept where PES has it; `heading_deg` likewise.
template <typename W>
void AlongPath(W& w, float* point, float& heading_deg, const Path& path, int ticks, const float* start, float metres_per_tick, bool stop_at_end,
               const Numbers& n = kNumbers) {
  for (int k = 0; k < 3; ++k) point[k] = start[k];
  const float km_h = w.ticks_per_second() * 60.0f * 60.0f / 1000.0f * metres_per_tick;
  if (n.standing_km_h >= km_h) return;
  if (path.count < 2) return;
  // Degrees from 0 below 360 of the way (dx, dz); 0 for no way at all.
  const auto head = [&](float to_x, float to_z, float from_x, float from_z) {
    if (to_z == from_z && to_x == from_x) {
      heading_deg = 0.0f;
      return;
    }
    float angle = w.angle_of(to_x - from_x, to_z - from_z);
    if (0.0f > angle) angle += 6.2831854820251465f;
    float degrees = angle * 57.2957763671875f;
    if (0.0f > degrees) degrees += 360.0f;
    else if (!(degrees < 360.0f)) degrees -= 360.0f;
    heading_deg = degrees;
  };
  float next[3] = {0.0f, 0.0f, 0.0f};
  for (int i = path.next; i < path.count; ++i) {
    for (int k = 0; k < 3; ++k) next[k] = path.points[i][k];
    const float dz = point[2] - next[2], dx = point[0] - next[0];
    const int needed = w.truncate(std::sqrt(dz * dz + dx * dx) / metres_per_tick);
    if (ticks > needed) {
      for (int k = 0; k < 3; ++k) point[k] = next[k];
      ticks -= needed;
    } else {
      head(next[0], next[2], point[0], point[2]);
      w.move(float(ticks) * metres_per_tick);
      ticks = 0;
    }
  }
  if (ticks <= 0) return;
  const int last = path.count - 1;
  for (int k = 0; k < 3; ++k) point[k] = path.points[last][k];
  if (stop_at_end) return;
  const float* end = path.points[last];
  const float* before = path.points[last - 1];
  head(end[0], end[2], before[0], before[2]);
  w.move(float(ticks) * metres_per_tick);
}

}  // namespace pes::lanes
