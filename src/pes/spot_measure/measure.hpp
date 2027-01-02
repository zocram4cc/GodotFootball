// 0x140591B70: how a spot lies to a man and to the ball. The rule; what it asks of PES's match is Match (pes_adapter.cpp).
#pragma once
#include <cstdint>

#include "../carrier_memory.hpp"

namespace pes::spot_measure {

using carrier::Vec3;

struct Measure {
  uint32_t side;                                     // of the man
  float from_him_deg, from_ball_deg, point_deg;      // bearings to the spot; of the ball to the point of 0x140599FF0
  float him_m2, ball_m2, him_to_ball_m2;             // squared distances
  float value;                                       // what the caller hands over
};
static_assert(sizeof(Measure) == 0x20);

class Match {
 public:
  virtual const Vec3& Place() = 0;       // the man's
  virtual const Vec3& Ball() = 0;
  virtual Vec3 Point599FF0() = 0;        // of the man and the spot, OPEN
  virtual float Atan2(float x, float z) = 0;

 protected:
  ~Match() = default;
};

// Degrees, 0 to 360; 0 when the two are one place on the ground.
inline float Bearing(Match& m, const Vec3& from, const Vec3& to) {
  constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float radians = m.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > radians) radians += kTurn;
  return radians * kDegrees;
}

inline float SquaredApart(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return dz * dz + dx * dx;
}

inline void MeasureSpot(Match& m, uint32_t man, const Vec3& spot, float value, Measure& out) {
  out.side = man >= 11 && man < 22 ? 1 : 0;
  const Vec3& at = m.Place();
  const Vec3& ball = m.Ball();
  out.from_him_deg = Bearing(m, at, spot);
  out.from_ball_deg = Bearing(m, ball, spot);
  out.him_m2 = SquaredApart(at, spot);
  out.ball_m2 = SquaredApart(ball, spot);
  out.him_to_ball_m2 = SquaredApart(at, ball);
  const Vec3 point = m.Point599FF0();
  out.point_deg = Bearing(m, ball, point);
  out.value = value;
}

}  // namespace pes::spot_measure
