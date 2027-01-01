// The rule, free of PES's memory. Angles in degrees, places in metres.
#pragma once
#include <cstdint>

#include "../touch_memory.hpp"

namespace pes::move_path {

using Vec3 = pes::touch::Vec3;

// Of a move's row (0x14063DA00).
struct Row {
  float least_length;  // +0x14: metres of the first leg at least
  float speed_kmh;     // +0x18: the ball speed the row is made for; 0: lengths are not scaled
  float turn;          // +0x20: OPEN, what 0x140470D60 is asked with
  float second_length;  // +0x2C: metres of the second leg
};

class Match {
 public:
  virtual bool BallIsOnItsWay() = 0;  // INF: 0x140A63F80
  virtual Vec3 Ball() = 0;
  virtual int TouchKind() = 0;        // of the last touch
  virtual int TouchWhat() = 0;        // OPEN: +0x38 of it
  virtual Vec3 TouchVelocity() = 0;   // INF: metres a second
  virtual float AngleOf(const Vec3& v) = 0;
  virtual Vec3 TouchEnd() = 0;        // INF: where the touch takes the ball
  virtual float HisFacing() = 0;
  virtual Row RowFor(int what, int move, float turn) = 0;
  virtual float FromBall(const Vec3& place) = 0;  // metres from the ball as it is now
  virtual Vec3 Along(float angle, float metres) = 0;
  virtual float Between(float course, float wanted, float turn) = 0;  // OPEN: 0x140470D60

 protected:
  ~Match() = default;
};

struct Path {
  Vec3 first, second;
};

// 0x14063D3C0. `move` is what the caller picked (0..6), `wanted` the course it is after.
Path MovePath(Match& match, uint32_t move, float wanted);

}  // namespace pes::move_path
