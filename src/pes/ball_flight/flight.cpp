#include "flight.hpp"

#include <cmath>

#include "ground.hpp"
#include "numbers.hpp"
#include "../windows_math.hpp"

namespace pes::ball_flight {
namespace {

// The spin a ball struck without spin has now: PES gives it one of six in turn.
Vec3 WobbleSpin(BallState& ball, Vec3 spin_radPerS, float dt) {
  ball.wobble_time = dt + ball.wobble_time;
  const int turn = int(ball.wobble_time / kWobblePeriod_s);
  if (turn < 0) return spin_radPerS;  // back in time, before the kick
  const Vec3& w = ball.wobble[turn % kWobbles];
  return {kSpinUnit_radPerS * w.x, kSpinUnit_radPerS * w.y, kSpinUnit_radPerS * w.z};
}

// The speed the drag is reckoned with. Up to dragSpeedMin it is the ball's. From there to dragSpeedMax it falls as the ball gets faster
// (the air's flow around a real ball changes there too), and beyond it grows again.
float DragSpeed(float speed, const BallConstants& tune) {
  const float max = MpsFromKmh(tune.dragSpeedMax), min = MpsFromKmh(tune.dragSpeedMin);
  if (speed > max) return (min - max) + (min - max) + speed;
  if (speed > min) return min + min - speed;
  return speed;
}

// The speed the Magnus force is reckoned with.
float MagnusSpeed(float speed, bool wobbles, const BallConstants& tune) {
  if (!wobbles) return Ramp(speed, 0.0f, kMagnusSpeedMax_mps) * kMagnusSpeedMax_mps;
  const float min = MpsFromKmh(tune.nonSpinMin), max = MpsFromKmh(tune.nonSpinMax);
  if (min >= speed) return 0.0f;
  return (speed >= max ? max : speed) * tune.nonSpinRate;
}

// The orientation after dt of the spin, of length 1 again.
Quaternion Turned(const Quaternion& q, Vec3 spin, float spin_squared, float dt) {
  const float rate = std::sqrt(spin_squared), half_angle = rate * dt * 0.5f;
  Vec3 axis = spin;
  if (rate != 0.0f) axis = {spin.x / rate, spin.y / rate, spin.z / rate};
  const float s = windows::sinf(half_angle), c = windows::cosf(half_angle);
  const float x = axis.x * s, y = axis.y * s, z = axis.z * s;
  const Quaternion r = {q.z * y - q.y * z + q.x * c + q.w * x,
                        q.x * z - q.z * x + q.y * c + q.w * y,
                        q.y * x - q.x * y + q.z * c + q.w * z,
                        q.w * c - q.x * x - q.y * y - q.z * z};
  const float squared = r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w;
  if (squared == 0.0f) return {0.0f, 0.0f, 0.0f, 1.0f};
  const float length = std::sqrt(squared);
  if (!(length > 0.0f)) return r;
  return {r.x / length, r.y / length, r.z / length, r.w / length};
}

float FloorUnder(const Vec3& p, bool pit) {
  return pit && (std::fabs(p.x) > kPitHalfLength_m || std::fabs(p.z) > kPitHalfWidth_m) ? kPitFloor_m : kBallRadius_m;
}

}  // namespace

Vec3 Acceleration(BallState& ball, Vec3 spin, float dt, const BallConstants& tune, bool without_spin) {
  const Vec3 v = ball.velocity;
  const float along_ground_squared = v.z * v.z + v.x * v.x;
  if (kNoAirBelow_m2ps2 >= along_ground_squared) return {0.0f, -kGravity_mps2, 0.0f};

  const float speed = std::sqrt(along_ground_squared);
  const bool wobbles = ball.wobbles != 0;
  if (wobbles) spin = WobbleSpin(ball, spin, dt);

  const float drag = tune.airRegistNormal * -kDragHalf * kAirDensity_kgPerM3 * kBallSection_m2 * DragSpeed(speed, tune);
  // (+ 0: PES adds gravity's x and z)
  Vec3 a = {drag * v.x + 0.0f, drag * v.y - kGravity_mps2, drag * v.z + 0.0f};
  if (without_spin) return a;

  // Magnus: across the flight and across the spin's axis.
  const float magnus = MagnusSpeed(speed, wobbles, tune) * tune.magnusRate * kPi * kPi * kBallRadiusSquared_m2 * kBallRadius_m;
  a.x += (v.z * spin.y - v.y * spin.z) * magnus;
  a.y += (v.x * spin.z - v.z * spin.x) * magnus;
  a.z += (v.y * spin.x - v.x * spin.y) * magnus;
  return a;
}

void Step(BallState& ball, float dt, const BallConstants& tune, const StepOptions& options) {
  const Vec3 from = ball.position, speed_before = ball.velocity;
  const Vec3 spin = {kSpinUnit_radPerS * ball.spin.x, kSpinUnit_radPerS * ball.spin.y, kSpinUnit_radPerS * ball.spin.z};
  const float spin_squared = spin.y * spin.y + spin.x * spin.x + spin.z * spin.z;
  Vec3 &p = ball.position, &v = ball.velocity;

  const bool moves = p.y > kBallRadius_m || spin_squared > 0.0f || v.x * v.x + v.y * v.y + v.z * v.z > 0.0f;
  if (moves) {
    const Vec3 a = Acceleration(ball, spin, dt, tune, options.without_spin);
    v = {a.x * dt + v.x, a.y * dt + v.y, a.z * dt + v.z};
    p = {dt * v.x + p.x, dt * v.y + p.y, dt * v.z + p.z};
  }
  if (options.turn) ball.orientation = Turned(ball.orientation, spin, spin_squared, dt);

  const float floor = FloorUnder(p, options.pit);
  if (moves && floor > p.y)
    TouchGround(ball, {from, speed_before, spin, floor, dt}, tune, options.without_spin);
  else  // what it did move, which is the speed above but for the last bits
    v = {(p.x - from.x) / dt, (p.y - from.y) / dt, (p.z - from.z) / dt};

  if (options.keep_first_speed && speed_before.y * dt + from.y >= kBallRadius_m) {
    p = {speed_before.x * dt + from.x, speed_before.y * dt + from.y, speed_before.z * dt + from.z};
    v = speed_before;
  }
}

}  // namespace pes::ball_flight
