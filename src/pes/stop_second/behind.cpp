// 0x14068DBA0: he is past the ball, well away from it, and his side's man on it has turned from him.
#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool BallTurnedAwayBehindHim(Match& match) {
  if (!match.IsBeyondOffsideLine(kNumbers.behind_offside_m)) return false;
  const uint32_t carrier = match.SidesManOnTheBall(match.Side());
  if (carrier >= kPlayers) return false;
  const uint32_t man = match.Man();
  const Vec3 him = match.Position(man), ball = match.Ball();
  const float dx = him.x - ball.x, dz = him.z - ball.z;
  if (kNumbers.behind_least_away2_m2 > dz * dz + dx * dx) return false;
  if (!match.IsPast(ball.x, him.x, match.ForwardByte(), kNumbers.behind_past_m)) return false;
  const float kick = match.KickBearing(carrier);
  const float body = match.Facing(carrier);
  const float heading = match.Heading();
  const float to_him = match.BearingFromBall(match.Position(man));
  const float kick_off = AngleBetween(kick, to_him), body_off = AngleBetween(body, to_him);
  const float turned = kick_off < body_off ? kick_off : body_off;
  if (!(kNumbers.behind_gone_deg > turned)) return true;
  const bool plays_forward =
      kNumbers.behind_forward_deg > AngleBetween(kick, heading) || kNumbers.behind_forward_deg > AngleBetween(body, heading);
  if (plays_forward && kNumbers.behind_ahead_of_ball_deg > AngleBetween(to_him, heading)) return false;
  return !(kNumbers.behind_turned_deg > turned);
}

}  // namespace pes::stop_second
