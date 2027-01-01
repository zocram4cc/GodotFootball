#include "match.hpp"

namespace pes::stop_second {

float TurnedBearing(Match& match, const Vec3& from, const Vec3& to) {
  constexpr float kTurn = 6.2831855f, kDegrees = 57.295776f;
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float radians = match.Atan2(to.x - from.x, to.z - from.z);
  if (0.0f > radians) radians += kTurn;
  return radians * kDegrees;
}

}  // namespace pes::stop_second
