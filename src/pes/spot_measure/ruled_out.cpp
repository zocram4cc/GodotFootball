#include <cmath>

#include "ruled_out.hpp"

namespace pes::spot_measure {

bool SpotRuledOut(RuleMatch& m, const Numbers& n, uint32_t man, const Measure& measure, const Vec3& spot) {
  const float box_half = m.BoxHalfWidth();
  if (!(box_half <= std::fabs(spot.z))) return true;
  const int side = man >= 11 && man < 22 ? 1 : 0;
  const float heading = m.SideHeading(side);
  if (!(std::fabs(m.AngleBetween(measure.from_ball_deg, heading)) <= n.heading_off_deg)) return true;
  const Vec3& ball = m.Ball();
  if (!(box_half - n.ball_inside_box_side_m <= std::fabs(ball.z))) return true;
  if ((0.0f > ball.z) != (0.0f > spot.z)) return true;  // the spot on the ball's side
  if (n.at_ball_m2 >= measure.him_to_ball_m2) return true;
  if (n.near_ball_m2 > measure.him_to_ball_m2 && m.Check5A0D20(man)) return true;

  const Vec3& me = m.Place(man);
  if (std::fabs(m.AngleBetween(m.Direction(ball, me), heading)) > n.heading_off_deg) return true;
  if (std::fabs(me.z - ball.z) > n.level_with_ball_m && std::fabs(me.z - spot.z) > n.level_with_spot_m &&
      n.straight_deg > std::fabs(m.AngleBetween(heading, measure.from_ball_deg)) &&
      std::fabs(m.AngleBetween(heading, measure.from_him_deg)) > n.turned_from_spot_deg)
    return true;

  // Somebody of the other side nearly as near the spot as he is.
  const float reach = std::sqrt(measure.him_m2) + n.opponent_margin_m;
  const uint32_t first = m.OtherSide() * 11;
  bool covered = false;
  for (uint32_t k = 0; k < 11 && !covered; ++k) {
    const uint32_t other = first + k;
    if (other >= 22 || !m.OnPitch(other)) continue;
    const Vec3& at = m.Place(other);
    const float dz = spot.z - at.z, dx = spot.x - at.x;
    covered = reach * reach > dz * dz + dx * dx;
  }
  if (!covered) return true;

  const float wide = std::fabs(me.z);
  if (!(wide <= std::fabs(ball.z)) && !(std::fabs(me.z - ball.z) <= n.wider_than_ball_m)) return false;
  if (n.apart_from_spot_m > std::fabs(me.z - spot.z)) return false;
  if (n.spot_off_heading_deg > std::fabs(m.AngleBetween(heading, measure.from_him_deg))) return false;
  if ((0.0f > ball.z - me.z) != (0.0f > spot.z - me.z)) return false;  // the ball and the spot on one side of him
  return !(wide > m.HalfWidth() - n.inside_touchline_m);
}

}  // namespace pes::spot_measure
