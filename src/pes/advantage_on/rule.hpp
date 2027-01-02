// Does play go on to the side that was fouled (0x14050FF50)? Yes while its man is nearer the ball than the offender's side's.
// `He` is the judge with the match around him (pes_adapter.cpp).
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::advantage_on {

struct Spot {
  float x, y, z;
};

inline float Flat(float dz, float dx) { return std::sqrt(dz * dz + dx * dx); }

template <std::size_t N>
bool Among(int kind, const int (&kinds)[N]) {
  for (const int k : kinds)
    if (kind == k) return true;
  return false;
}

template <class He>
bool IsOn(He& he, const Numbers& n) {
  if (he.Clock() / n.third < he.Waited()) return false;
  if (he.Kind() == 3 || he.IsOver()) return false;
  if (he.Kind() == n.kind_card && he.CardOfTheMan() == n.card && !he.OtherTeamHasHimListed()) return false;
  if (he.Kind() == 1 || !he.MayStillPlayOn()) return false;

  he.LookAtTheScene();
  const uint32_t side = he.OffendersSide();
  const uint32_t theirs = he.NearestOfSide(side ^ 1), ours = he.NearestOfSide(side);
  if (theirs > 21) return false;
  if (ours > 21) return true;
  const int action = he.ActionOf(theirs);
  if (action == n.down || he.IsOutOfIt(action)) return false;

  const int scene = he.SceneKind();
  if (Among(scene, n.taken_kinds)) {
    if (!he.SceneIsRunning() || side == he.SceneSide()) {
      he.Forget();
      return false;
    }
  } else if (!Among(scene, n.restart_kinds)) {
    he.Forget();
    return false;
  }

  const Spot one = he.Place(theirs), other = he.Place(ours);  // read again below: the same records
  const Spot ball = he.RealBall();
  const float one_z = one.z - ball.z, other_z = other.z - ball.z, one_x = one.x - ball.x, other_x = other.x - ball.x;
  const Spot restart = he.RestartSpot(ball);
  const float apart = Flat(restart.z - ball.z, restart.x - ball.x);
  if (n.at_the_ball_m > apart) return !(Flat(one_z, one_x) > Flat(other_z, other_x));
  const Spot seen = he.BallOfTheAnalysis();
  const float theirs_far = Flat(other.z - seen.z, other.x - seen.x) + apart;
  return !(Flat(one.z - seen.z, one.x - seen.x) > theirs_far);
}

}  // namespace pes::advantage_on
