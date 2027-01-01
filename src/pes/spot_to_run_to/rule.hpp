// Is the spot one he can run to for the ball (0x1405A60F0)? He gets there before the nearest opponents, it lies the right
// way, and neither he nor it is too far from the ball. `He` answers about the match.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::spot_to_run_to {

struct Spot {
  float x, y, z;
};

template <class He>
bool Is(He& he, const Numbers& n, const Spot& spot) {
  if (!he.MayRunAtAll(n.first_ask_m)) return false;
  const Spot& at = he.Place();
  if (std::fabs(spot.z - at.z) > n.across_m) return false;
  he.LookAtHisSide();
  if (he.IsRuledOutWhereHeIs()) return false;
  const float end = float(he.End());  // the sign of x at his own goal
  if (end * spot.x > he.FieldLine()) return false;
  const float attack = he.AttackBearing();
  const float to_spot = he.Bearing(at, spot);
  if (he.Apart(attack, to_spot) > n.ahead_deg && std::fabs(at.z - spot.z) > n.aside_m) return false;

  const Spot& ball = he.Ball();
  const float line = he.TheirLine();
  if (he.Count(n.kind) <= 0 && !he.LineAllows(line, ball.x, n.line_slack_m)) return false;

  const float ball_to_spot = he.Bearing(ball, spot);
  const float ball_to_him = he.Bearing(ball, at);
  if (n.straight_deg > he.Apart(attack, ball_to_spot) && n.straight_deg > he.Apart(attack, ball_to_him)) return false;
  if (he.Count(n.kind) <= 0 && at.x * end > ball.x * end && std::fabs(at.x - ball.x) > n.behind_ball_m) return false;
  if (he.Rank() > n.rank_allowed) return false;

  const float hx = at.x - ball.x, hz = at.z - ball.z, sz = spot.z - ball.z;
  const float he_squared = hz * hz + hx * hx;
  const float sx = spot.x - ball.x;
  const float spot_squared = sz * sz + sx * sx;
  if (he.Count(n.kind) > 0) {
    if (spot_squared > n.target_far_squared) return false;
  } else if (he_squared > n.he_far_squared) {
    return false;
  }

  const float mz = at.z - spot.z, mx = at.x - spot.x;
  const float mine = mz * mz + mx * mx;
  he.LookAtTheOpponents();
  for (int i = 0; i < n.opponents_asked; ++i) {
    const uint32_t man = he.NearOpponent(i);
    if (man > 21) return false;
    const Spot& his = he.Where(man);
    const float dz = his.z - spot.z, dx = his.x - spot.x;
    if (mine > dz * dz + dx * dx) return false;
  }
  return !he.SomethingIsInTheWay(to_spot, n);
}

}  // namespace pes::spot_to_run_to
