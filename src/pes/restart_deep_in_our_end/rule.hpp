// A restart of one kind deep in this side's own end (0x140529F60): marking hands its men back differently then.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::restart_deep_in_our_end {

// `He` answers about the scene, the ball and the field. `end` is the sign of x at the side's own goal.
template <class He>
bool Is(He& he, const Numbers& n) {
  he.LookAtTheScene();
  if (he.SceneState() != n.state || he.SceneKind() != n.kind) return false;
  he.LookAtTheField();
  const float limit = n.inside_m - he.FieldAt18();
  const float end = he.End(), half = he.FieldAt1C();
  // Written the ways round that take PES's side for a number that is not one.
  if (limit > end * he.BallX() && half > std::fabs(he.BallZ())) return true;
  if (end * he.SeenBallX() > limit) return false;
  return !(std::fabs(he.SeenBallZ()) > half);
}

}  // namespace pes::restart_deep_in_our_end
