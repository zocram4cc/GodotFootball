// How a man runs in for a cross (0x140619000): 0 towards the ball's side, 2 away from it. The start is by which side of the
// ball across the pitch. Sent far, he goes near after all if he is at least as near it as a listed mate at his depth.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::cross_run_how {

inline constexpr int kNear = 0, kFar = 2;

struct Spot {
  float x, y, z;
};

template <class He>
int How(He& he, const Numbers& n) {
  const int planned = he.PlannedRun(n.set_role);  // -1: none
  if (planned >= 0) return planned;

  const float mine = he.MyPlace().z, ball = he.BallZ();
  int how = (!(0.f > mine) ? 1.f : -1.f) == (0.f > ball ? -1.f : 1.f) ? kNear : kFar;  // !(>): PES's side for a NaN, here and below
  he.Reconsider(how);
  const bool forced_far = he.IsForcedFar();
  if (forced_far) how = kFar;
  const float half = he.AreaHalfWidth();
  if (how != kFar) return how;

  for (int i = 0; i < 4; ++i) {
    const uint32_t man = he.Listed(i);
    if (man > 21 || !he.IsPlaying(man) || man == he.Me()) continue;
    const Spot& his = he.Place(man);
    const Spot& me = he.MyPlace();
    if (forced_far) {
      const float dz = his.z - me.z, dx = his.x - me.x;
      if (n.apart_squared > dz * dz + dx * dx) continue;
    }
    if (std::fabs(his.z) > half + n.wider_m) continue;
    if (std::fabs(his.x - me.x) > n.level_m) continue;
    if (!(std::fabs(me.z - he.BallZ()) > std::fabs(his.z - he.BallZ()))) return kNear;
  }
  return how;
}

}  // namespace pes::cross_run_how
