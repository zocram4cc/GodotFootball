// 0x140596C30: the place a cross to this man is aimed at.
#include "men.hpp"

namespace pes::cross_men {

namespace {
constexpr int kRoleAtTheEdge = 38, kCodeRunsOn = 2, kCodeBehind = 4;  // OPEN
}

Vec3 CrossTarget(Match& m, const Numbers& n, uint32_t man) {
  const int side = SideOf(int32_t(man));
  // A man without a number below 11 has no role here; one who is no man takes the first's.
  int role = 0;
  if (man >= kPlayers) role = m.RoleOf(side, 0);
  else role = m.RoleOf(side, man % kTeam);

  const float line = m.Line599E90(side, man);
  const int8_t forward = m.Forward(side);
  const Vec3& at = m.Place(man);
  const Vec3 point = m.PointOf76240(man);
  if (!m.InTheWayToGoal(man) && role != kRoleAtTheEdge) return point;
  if (role == 36 || role == 37) return {line, 0.0f, at.z};
  if (role >= 29 && role <= 31) {
    const int code = m.PositionCode(man);
    if (code == kCodeRunsOn) {
      float heading = m.SideHeading(side);
      if (0.0f > heading) heading += 360.0f;
      else if (!(heading < 360.0f)) heading -= 360.0f;
      return m.RunOn(at, heading, n.run_on_m);
    }
    if (code == kCodeBehind) return {point.x, point.y, at.z - (point.z - at.z)};  // mirrored about him across the pitch
  }

  // Else where the way he is going to take crosses the line.
  const uint8_t points = m.PointsAhead(man);
  if (points == 0) return point;
  const float up = float(forward) * line;
  int first = -1;
  for (uint8_t i = 0; i < points; ++i)
    if (float(forward) * m.PointAhead(man, i).x > up) {
      first = i;
      break;
    }
  const Vec3 left = {line, 0.0f, n.line_half_width_m}, right = {line, 0.0f, -n.line_half_width_m};
  Vec3 found;
  if (first <= 0) {
    if (m.Crosses(found, at, m.PointAhead(man, 0), left, right)) return found;
    return {line, point.y, point.z};
  }
  const Vec3& after = m.PointAhead(man, uint8_t(first));
  const Vec3& before = m.PointAhead(man, uint8_t(first - 1));
  if (m.Crosses(found, after, before, left, right)) return found;
  return point;
}

}  // namespace pes::cross_men
