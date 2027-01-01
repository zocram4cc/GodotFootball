// How far it is to the edge of the pitch from a place along a bearing (PES's way). No address of PES's here; bearings in degrees, atan(x, z).
#pragma once
#include <cmath>

namespace pes::room_to_the_line {

struct Point {
  float x, y, z;
};

inline float InACircle(float degrees) {
  if (0 > degrees) return degrees + 360.0f;
  return !(degrees < 360.0f) ? degrees - 360.0f : degrees;
}

// The edge the bearing points at, as a line twice the pitch's size, by the bearings to its four corners. False: none (a bearing that is no number).
// `length` and `width` are the halves.
inline bool EdgeFor(float bearing, float length, float width, float to_a, float to_b, float to_c, float to_d, Point& from_end, Point& to_end) {
  const float far_length = length * 2, far_width = width * 2;
  if (!(bearing < to_a) && to_b > bearing) from_end = {length, 0, far_width}, to_end = {length, 0, -far_width};
  else if (!(bearing < to_b) && to_c > bearing) from_end = {far_length, 0, -width}, to_end = {-far_length, 0, -width};
  else if (!(bearing < to_c) && to_d > bearing) from_end = {-length, 0, -far_width}, to_end = {-length, 0, far_width};
  else if ((!(bearing < to_d) && 360.0f > bearing) || (to_a > bearing && !(bearing < 0))) from_end = {-far_length, 0, width}, to_end = {far_length, 0, width};
  else return false;
  return true;
}

}  // namespace pes::room_to_the_line
