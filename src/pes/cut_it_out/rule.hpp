// At a restart with the ball still nobody's: can this man get onto its way and cut it out (0x140674F00)? `He` answers about
// the match (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::cut_it_out {

struct Spot {
  float x, y, z;
};

template <class He>
bool CanHe(He& he, const Numbers& n) {
  if (he.SomebodyHasTheBall()) return false;
  if (he.TeamsWordForHim() == n.excluded_word) return false;
  const int kind = he.SceneKind();
  bool asked = false;
  for (const int k : n.scene_kinds) asked = asked || kind == k;
  if (!asked) return false;

  he.LookAtTheBall();
  Spot aim = he.BallOfTheAnalysis();
  const uint32_t taker = he.Taker();
  if (taker > 21) return false;
  if (he.MotionAim(taker) == n.aiming) he.HisAim(taker, aim);

  const Spot& ball = he.Ball();
  float bearing = 0.f;
  if (!(aim.z == ball.z && aim.x == ball.x)) {
    bearing = he.Atan2(aim.x - ball.x, aim.z - ball.z);
    if (0.f > bearing) bearing += 6.2831855f;
    bearing *= 57.295776f;
    if (0.f <= bearing) {
      if (!(bearing < 360.f)) bearing -= 360.f;
    } else {
      bearing += 360.f;
    }
  }
  he.Move(aim, bearing, n.past_m);

  const Spot meet = he.WhereHisWayCrosses(ball, aim);  // y: how far along, negative: not at all
  if (0.f > meet.y) return false;
  const int frames = he.FramesToGetTo(meet);
  if (frames >= int(n.never)) return false;
  if (frames <= int(he.FramesASecond() * n.start_s + 0.5f)) return false;
  const Spot then = he.BallIn(uint32_t(frames));
  if (then.y > n.head_high_m) return false;
  const float dz = meet.z - then.z, dx = meet.x - then.x;
  if (dz * dz + dx * dx > n.reach_squared) return false;

  const Spot& speed = he.BallVelocity();
  const float flat = std::sqrt(speed.z * speed.z + speed.x * speed.x);
  const float a_frame = flat / float(int64_t(he.FramesASecond() + 0.5f));
  if (0.f > a_frame) return false;  // a pace that is not a number goes on, as in PES
  const float az = ball.z - meet.z, ax = ball.x - meet.x;
  const float squared = az * az + ax * ax;
  const float grace = float(int64_t(he.FramesASecond() * n.grace_s + 0.5f));
  return !(float(frames) > std::sqrt(squared) / a_frame + grace);
}

}  // namespace pes::cut_it_out
