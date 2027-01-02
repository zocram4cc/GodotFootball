// 0x14068DE30: he makes for one side of the pitch while the man on the ball runs and kicks to the other and does not face him.
#include "numbers.hpp"
#include "rules.hpp"

namespace pes::stop_second {

bool TheyGoDifferentWays(Match& match) {
  const uint32_t carrier = match.ManOnTheBall();
  if (carrier >= kPlayers) return false;
  const uint32_t man = match.Man();
  if (kNumbers.ways_least_away2_m2 > match.SquaredDistance(man, carrier)) return false;
  const Vec3 him = match.Position(man);
  const Vec3 place = match.Place();
  const float to_place = TurnedBearing(match, him, place);
  const float his_side = !(him.z > place.z) ? 0.0f : 180.0f;  // across the pitch, the way his place lies
  if (Apart(his_side, to_place) > kNumbers.ways_most_off_side_deg) return false;
  if (!match.IsPast(match.Position(carrier).x, match.Position(man).x, match.ForwardByte(), kNumbers.ways_past_m)) return false;
  if (!match.IsBeyondOffsideLine(kNumbers.ways_offside_m)) return false;
  const float course = match.Course(carrier);
  const float kick = match.KickBearing(carrier);
  const float to_him = match.BearingOfMen(carrier, man);
  const float other_side = Wrapped(his_side + 180.0f);
  if (kNumbers.ways_least_him_off_deg > Apart(to_him, other_side)) return false;
  if (Apart(other_side, course) > kNumbers.ways_most_off_side_deg) return false;
  if (Apart(other_side, kick) > kNumbers.ways_most_off_side_deg) return false;
  const float body = match.Facing(carrier);
  const float to_his_place = TurnedBearing(match, match.Position(carrier), place);
  return !(kNumbers.ways_not_facing_deg > Apart(body, to_his_place));
}

}  // namespace pes::stop_second
