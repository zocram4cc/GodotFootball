// Where two ways across the pitch cross, as seen from above. Rules only; pes_adapter.cpp hands them PES's points.
#pragma once
#include <cmath>

namespace pes::lines_cross {

struct Point {
  float x, y, z;  // metres, y up
};

// Where the line through a and a_to meets the one through b and b_to, looking only at x and z; y is the height on the way from a.
// False when they are as good as parallel.
inline bool MeetingPoint(const Point& a, const Point& a_to, const Point& b, const Point& b_to, Point& out) {
  constexpr float kParallel = 1.1920928955078125e-07f;  // the step of a float at 1
  const float ax = a_to.x - a.x, az = a_to.z - a.z, bx = b_to.x - b.x, bz = b_to.z - b.z;
  const float across = ax * bz - bx * az;
  if (!(kParallel <= std::fabs(across) || std::isnan(across))) return false;
  const float t = (bz * (b.x - a.x) - bx * (b.z - a.z)) / across;
  out = {ax * t + a.x, (a_to.y - a.y) * t + a.y, az * t + a.z};
  return true;
}

}  // namespace pes::lines_cross
