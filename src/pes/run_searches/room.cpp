// 0x140643F50: the side's man on the ball is out wide, nobody is close before him and he has the ball or is turned to it.
#include <cmath>

#include "searches.hpp"

namespace pes::run_searches {

bool CrosserHasRoom(Match& m, const Numbers& n, int side) {
  uint32_t holder = m.BallHolder();
  if (holder >= kPlayers) {
    holder = m.NextOnBall();
    if (holder >= kPlayers || int(holder >= kTeam) != side) return false;
  }
  const int8_t forward = m.Forward(side);
  const Vec3& at = m.Place(holder);
  const Lines& lines = m.Pitch();
  const float box = lines.box_line;
  // Wide; and, where no cross is on, deep.
  if (!m.CrossIsOn(side, holder) && box - n.short_of_box_for_room_m > float(forward) * at.x) return false;
  if (lines.box_half_width + n.beside_box_m > std::fabs(at.z)) return false;

  const float heading = m.SideHeading(side);
  for (const Numbers::Cone& cone : n.cones)
    if (m.OtherInCone(holder, heading, cone.half_deg, cone.length_m, false, true)) return false;

  if (m.BallHolder() < kPlayers) return true;
  const Vec3& ball = m.Ball();
  const float dx = at.x - ball.x, dz = at.z - ball.z;
  if (n.ball_at_feet_m2 > dz * dz + dx * dx) return true;
  const float to_ball = m.Heading(at, ball);
  return n.facing_the_ball_deg > std::fabs(m.AngleBetween(heading, to_ball));
}

}  // namespace pes::run_searches
