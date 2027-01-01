// 0x1405A4F40: nobody of the other side stands ahead of this man, and the man on the ball can still look his way.
#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool ManOnTheBallIsFree(Match& match, const Vec3& place) {
  const uint32_t man = match.Man();
  if (!match.IsBeyondOffsideLine(kNumbers.free_offside_m)) return false;
  const int side = match.Side();
  const uint8_t forward = match.ForwardByte();
  const float line = match.OffsideLine(side ^ 1);
  const Vec3 ball = match.Ball();
  if (!match.IsPast(line, ball.x, forward, kNumbers.free_ball_line_m)) return false;
  if (!match.IsPast(match.Ball().x, match.Position(man).x, forward, kNumbers.free_near_line_m) &&
      !match.IsPast(line, match.Ball().x, forward, kNumbers.free_near_line_m))
    return false;
  const float heading = match.Heading();
  if (match.OpponentInCone(man, heading, kNumbers.free_close_cone_deg, kNumbers.free_close_m, 1)) return false;
  if (match.OpponentInCone(man, heading, kNumbers.free_mid_cone_deg, kNumbers.free_mid_m, 1)) return false;
  if (match.OpponentInCone(man, heading, kNumbers.free_far_cone_deg, kNumbers.free_far_m, 0)) return false;
  if (float(int8_t(forward)) * match.Position(man).x > match.BoxLine() - kNumbers.free_short_of_box_m) return false;
  const Vec3 now = match.Ball();
  const float dz = place.z - now.z, dx = place.x - now.x;
  if (dz * dz + dx * dx > kNumbers.free_most_place2_m2) return false;
  const uint32_t carrier = match.SidesManOnTheBall(side);
  if (carrier >= kPlayers) return false;
  const float body = match.Facing(carrier);
  if (AngleBetween(body, match.BearingFromBall(place)) > kNumbers.free_most_turned_deg) return false;
  // man is one of the 22 here: PES's answer for a number past them is yes
  return man >= kPlayers || match.ForwardRank(man) <= kNumbers.free_last_forward_rank;
}

}  // namespace pes::stop_second
