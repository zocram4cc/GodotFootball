#include "stop.hpp"

#include <cmath>

namespace pes::ahead_stop {

bool IsOver(Match& m, uint32_t player, const Flags& flags, const Numbers& n) {
  if (flags.over || (flags.first_of_two && flags.second_of_two)) return true;
  if (flags.small_ends && n.small_value > m.Value()) return true;
  if (!m.CanStillPlay(player)) return true;
  if (m.Value() > n.large_value) return true;

  const float heading = m.AttackHeading();
  const float from_ball = m.BearingFromBall(player);
  if (std::fabs(m.Turn(heading, from_ball)) > n.ahead_cone) return true;
  if (m.Forward() * m.Place(player).x > m.BoxLine()) return true;
  if (m.IsBeyondTheirLine(player, n.line_margin)) return true;
  if (!m.IsBeyondTheOtherLine(player, n.line_of_them_margin)) return true;
  float nearest = 0.0f;
  if (m.NearestOpponent(player, nearest) && n.marked_squared > nearest) return true;

  const uint32_t carrier = m.Carrier();
  if (carrier < kPlayers) {
    if (!m.OpponentTheWayFromTheBall(n.way_cone, n.way_reach)) return true;
    if (std::fabs(m.Turn(m.Facing(carrier), from_ball)) > n.carrier_turned) return true;
  }
  const Vec3 him = m.Place(player), ball = m.BallPlace();
  const float dx = him.x - ball.x, dz = him.z - ball.z;
  return n.at_the_ball > dz * dz + dx * dx;
}

}  // namespace pes::ahead_stop
