#include <cmath>
#include <cstdlib>

#include "lanes.hpp"

namespace pes::spot_measure {

bool WayAcrossHolds(LaneMatch& m, const LaneNumbers& n, int asked_side, uint32_t man, const Vec3& spot) {
  const float heading = m.SideHeading(asked_side);
  const Vec3& at = m.Place();
  const float ticks = float(int64_t(uint32_t(int64_t(m.TicksPerSecond() * n.seconds_ahead + 0.5f))));
  const Vec3 v = m.Velocity();
  float x = ticks * v.x + at.x;
  const float z = ticks * v.z + at.z;

  const int side = man >= 11 && man < 22 ? 1 : 0;
  const float line = m.OtherLine(side ^ 1);
  const uint8_t forward = uint8_t(m.Forward(side));
  // Where he will be, held at the other side's line when he gets past it only then.
  if (!m.Past(line, at.x, forward, 0.0f) && m.Past(line, x, forward, 0.0f)) x = line;

  float to_spot = 0.0f;
  if (!(spot.z == z && spot.x == x)) {
    to_spot = m.Atan2(spot.x - x, spot.z - z);
    if (0.0f > to_spot) to_spot += 6.2831854820251465f;
    to_spot *= 57.2957763671875f;
  }
  if (n.heading_off_deg > std::fabs(m.AngleBetween(to_spot, heading))) return true;

  const Vec3& ball = m.Ball();
  if ((0.0f > spot.z - at.z) == (0.0f > ball.z - at.z)) return true;  // the spot and the ball on one side of him
  const bool below = at.z > spot.z;
  const uint8_t first = m.LaneOf(below ? at : ball);
  const uint8_t last = m.LaneOf(below ? spot : at);
  if (std::abs(int(last) - int(first)) <= 0 || first > last) return true;

  uint8_t most = 0;
  for (uint8_t lane = first; lane <= last; ++lane) {
    const uint8_t mark = m.Mark(side < 2 ? side ^ 1 : 0, lane);
    if (most < mark) most = mark;
    else if (most > mark && mark < n.low_mark) return false;
  }
  return true;
}

}  // namespace pes::spot_measure
