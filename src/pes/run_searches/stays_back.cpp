// 0x140645BA0: the man does not go in.
#include <cmath>

#include "searches.hpp"

namespace pes::run_searches {

namespace {
constexpr int kPositionCodeLeftOut = 8;
constexpr uint32_t kPassKinds = 3, kPassKind16 = 16;
}  // namespace

bool StaysBack(Match& m, const Numbers& n, int32_t man) {
  const int side = SideOf(man);
  const int8_t forward = m.Forward(side);
  const uint32_t crosser = m.CrossingMan(side);
  if (crosser >= kPlayers) return false;
  if (m.PositionCode(uint32_t(man)) == kPositionCodeLeftOut) return false;
  const Lines& lines = m.Pitch();
  const float mark = lines.penalty_mark;
  if (float(forward) * m.Ball().x > mark + n.ball_beyond_mark_m) return false;

  // A pass on its way past the other side's line to a place far from the ball, turned off the attack's heading.
  const uint32_t kind = m.EventKind();
  const float heading = m.SideHeading(side);
  if ((kind - 1 <= kPassKinds - 1 || kind == kPassKind16) && m.AreaOfBall(forward) == 0) {
    const Vec3 end = m.EventEnd();
    const Vec3& ball = m.Ball();
    const float dz = end.z - ball.z, dx = end.x - ball.x;
    const float squared = dz * dz + dx * dx;
    const float towards = m.Heading(end, ball);
    const int other = side < 2 ? side ^ 1 : 0;
    if (m.Past(m.LineOfSide40(other), ball.x, uint8_t(forward), 0.0f) && squared > n.deep_place_m &&
        n.pass_turned_off_deg > std::fabs(m.AngleBetween(heading, towards)))
      return false;
  }

  const uint32_t number = NumberOf(uint32_t(man));
  const int position = m.PositionOf(side, number);
  const float box_half = lines.box_half_width;
  const bool forward_position = position >= 9;
  if (forward_position && uint32_t(man) < kPlayers && m.Depth247BE(uint32_t(man)) > 1 && std::fabs(m.Ball().z) > box_half + n.ball_past_box_side_m)
    return false;

  const bool by_concept = m.KeptByConcept(side, number, uint32_t(man));
  if (m.TeamOrder(side, 7) || by_concept) {
    if (uint32_t(man) < kPlayers && m.Depth247BE(uint32_t(man)) > 2) return false;
    if (position >= 7) return false;
  }
  if (m.SideCrosserHasRoom(side)) return false;
  if (m.Check644B80(uint32_t(man)) || m.Check644650(uint32_t(man)) || m.Check644930(uint32_t(man))) return false;

  // He stays when the crosser cannot do anything at once; otherwise only if 0x140645920 says so.
  const float facing = m.Facing(crosser);
  const float runs = m.RunsTo(crosser);
  const Vec3 v = m.Velocity(crosser);
  const float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  const Vec3& me = m.Place(uint32_t(man));
  const bool ball_wide_and_deep = std::fabs(m.Ball().z) > box_half && float(forward) * m.Ball().x > mark - n.ball_short_of_mark_m;
  if (!ball_wide_and_deep && !(n.turned_away_deg > std::fabs(m.AngleBetween(heading, facing))) &&
      !(n.turned_away_deg > std::fabs(m.AngleBetween(heading, runs))) && !(speed > m.KmhToATick(n.running_kmh))) {
    const Vec3& ball = m.Ball();
    const float dz = ball.z - me.z, dx = ball.x - me.x;
    if (!(dz * dz + dx * dx > n.near_the_ball_m2) && m.Record26(crosser) < 3) {
      const uint8_t value = m.Record34(uint32_t(man));  // OPEN: 0 or 1, by the side of the pitch he is on
      if (float(forward) * me.z > 0.0f ? value == 0 : value == 1) return true;
    }
  }
  return m.Check645920(uint32_t(man));
}

}  // namespace pes::run_searches
