// 0x140642D00: how many men a side sends in for a cross.
#include <cmath>

#include "searches.hpp"

namespace pes::run_searches {

uint8_t MenForTheCross(Match& m, const Numbers& n, int side) {
  if (m.FourMenForced(side)) return uint8_t(n.most_men);
  const int8_t forward = m.Forward(side);
  m.Asked8E08(side);
  const int setting = m.CrossSetting(side);
  if (setting <= 1 || m.TeamOrder(side, 6)) return uint8_t(n.few_men);
  if (m.TeamOrder(side, 7) && setting > 2 && float(forward) * m.Ball().x > n.ball_up_for_most_m) return uint8_t(n.some_men);

  uint32_t holder = m.BallHolder();
  if (holder >= kPlayers) {
    holder = m.NextOnBall();
    if (holder >= kPlayers) return uint8_t(n.few_men);
    if (m.SquaredFromHolderOrNext(holder) > n.next_man_far_m) return uint8_t(n.few_men);
  }
  // The ball low and inside the last stretch.
  if (m.BallHeight() > n.ball_high_m) return uint8_t(n.few_men);
  const Lines& lines = m.Pitch();
  if (lines.box_line > float(forward) * m.Ball().x) return uint8_t(n.few_men);

  const float attack = m.AttackHeading(forward);
  const float inward = m.Ball().z > 0.0f ? 0.0f : 180.0f;
  const float facing = m.Facing(holder);
  if (m.AngleToHeading(facing, attack) > n.heading_off_attack_deg) return uint8_t(n.few_men);
  if (!(lines.penalty_mark <= float(forward) * m.Ball().x) && n.heading_off_inward_deg > std::fabs(m.AngleBetween(facing, inward)))
    return uint8_t(n.few_men);

  // Nobody about: three. Somebody close: two.
  if (m.CrowdAround(holder, n.crowd_wide_m) == 0) return uint8_t(n.some_men);
  if (std::fabs(m.Ball().z) > lines.box_half_width) return uint8_t(n.some_men);
  if (m.Near6E300(holder)) return uint8_t(n.few_men);
  if (m.CrowdAround(holder, n.crowd_near_m) != 0) return uint8_t(n.few_men);
  return uint8_t(m.OtherInCone(holder, attack, n.cone_half_deg, n.cone_m, false, true) ? n.few_men : n.some_men);
}

}  // namespace pes::run_searches
