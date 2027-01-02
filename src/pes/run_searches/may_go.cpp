// 0x1405A8290: may this man go in for a cross.
#include <cmath>
#include <xmmintrin.h>

#include "deg.hpp"

namespace pes::run_searches {

namespace {

constexpr int kRoleNeedingLeave = 30, kLeave = 48, kRoleLeftInTheMiddle = 38;  // OPEN
constexpr int kPositionNotCrowded = 9;

// Roles PES counts among those in the middle without asking 0x140A4C9A0 first.
bool CountsAtOnce(int role) {
  switch (role) {
    case 29: case 30: case 31: case 32: case 33: case 36: case 37: case 39: case 44: return true;
    default: return false;
  }
}

// The mates already in or arriving at the goal area's width.
uint8_t MatesInTheMiddle(Match& m, const Numbers& n, int side, int32_t man, int32_t passer, int8_t forward, float box) {
  const float goal_area = m.Pitch().goal_area_half_width;
  uint8_t count = 0;
  for (uint32_t k = 0; k < kTeam; ++k) {
    const uint32_t mate = uint32_t(side) * kTeam + k;
    if (mate >= kPlayers || !m.OnPitch(mate) || mate == uint32_t(man) || man == passer) continue;  // PES compares the man, not the mate, with the passer
    const Vec3& at = m.Place(mate);
    const int role = m.RoleOf(side, k);
    if (role != kRoleLeftInTheMiddle) {
      if (!CountsAtOnce(role)) {
        if (!m.MovedAside(mate, n.aside_margin_m)) continue;
        if (float(forward) * at.x > box) continue;
      }
      if (std::fabs(at.z) > goal_area + n.beside_goal_area_counted_m) continue;
    }
    if (!(box - n.short_of_box_counted_m <= float(forward) * at.x) && !m.Past(m.Ball().x, at.x, uint8_t(forward), n.past_counted_m)) continue;
    ++count;
  }
  return count;
}

// With two in the middle already and the ball near his own line, only the two nearest the goal join, and none where a role 38 man is near it.
bool RoomInTheCrowd(Match& m, const Numbers& n, int side, int32_t man, int8_t forward, const Vec3& at) {
  const Ranking& list = m.RankedFromGoal(forward);
  if (uint32_t(man) < kPlayers && list.place_of[man] > 1) return false;
  if (std::fabs(at.z) > m.Pitch().goal_area_half_width + n.crowd_beside_goal_area_m) return false;
  for (uint32_t i = 0; i < kTeam; ++i) {
    const uint32_t mate = uint32_t(m.RankedFromGoal(forward).entry[side * kTeam + i].man);
    if (mate >= kPlayers || mate == uint32_t(man)) continue;
    if (m.SquaredFromGoal(forward, mate) > n.crowd_near_goal_m2) break;
    if (m.RoleOf(side, mate % kTeam) == kRoleLeftInTheMiddle) return false;
  }
  return true;
}

// Both his way to where the cross would go and the passer's are open, and there is time for him to get there.
bool CanGetThere(Match& m, const Numbers& n, int side, int32_t man, uint32_t passer, const Vec3& at) {
  const Vec3 target = m.TargetOf596C30(uint32_t(man));
  const float to_target = target.z == at.z && target.x == at.x ? 0.0f : Towards(m, target.x - at.x, target.z - at.z);
  const Vec3& ball = m.Ball();
  const float from_ball = target.z == ball.z && target.x == ball.x ? 0.0f : Towards(m, target.x - ball.x, target.z - ball.z);
  if (m.OtherInCone(uint32_t(man), to_target, n.cone_to_him_deg, n.cone_to_him_m, false, false)) return true;
  if (m.OtherInCone(passer, from_ball, n.cone_from_passer_deg, n.cone_from_passer_m, false, true)) return true;

  uint32_t from = 0, to = 0;
  m.TicksOf401C0(side, NumberOf(uint32_t(man)), from, to);
  const Vec3 v = m.Velocity(uint32_t(man));
  const float running = m.KmhToATick(n.reach_kmh);
  const uint32_t needed = uint32_t(int64_t(m.TicksPerSecond() * n.reach_seconds + 0.5f));
  if (to - from < needed) return false;
  return !(std::sqrt(v.z * v.z + v.x * v.x) > running * n.reach_share);
}

}  // namespace

bool MayGoForACross(Match& m, const Numbers& n, int32_t man, bool wide_only) {
  const Lines& lines = m.Pitch();
  const float box_half = lines.box_half_width;
  if (box_half > std::fabs(m.Ball().z)) return false;
  if (wide_only && n.not_wide_of_m > std::fabs(m.PointOf76240(uint32_t(man)).z)) return false;

  const int side = SideOf(man);
  const uint32_t number = NumberOf(uint32_t(man));
  if (m.RoleOf(side, number) == kRoleNeedingLeave && m.Flag29C(side, number) && m.ValueB748(side, number) != kLeave) return false;
  const Vec3& at = m.Place(uint32_t(man));
  if (std::fabs(at.z - m.Ball().z) > n.too_far_across_m) return false;

  // Asked of the side or by his instructions he may come from farther back.
  bool asked = m.TeamOrder(side, 7);
  if (!asked) {
    if (m.KeptByConcept(side, number, uint32_t(man))) asked = true;
    else if (!m.MayComeFromBehind(side)) return false;
  }
  const float line = m.CrossingLine(side);
  const int8_t forward = m.Forward(side);
  if (!m.Past(line, m.Ball().x, uint8_t(forward), asked ? n.short_of_line_ordered_m : n.short_of_line_m)) return false;
  const float box = lines.box_line;
  if (box - n.short_of_box_m_at_most > float(forward) * m.Ball().x) return false;

  // Wider than the ball on the ball's side.
  const float ball_z = m.Ball().z;
  if (std::fabs(at.z) > std::fabs(ball_z) && (0.0f > ball_z) == (0.0f > at.z)) return false;
  const bool room = m.SideCrosserHasRoom(side);
  if (!room && n.near_across_m > std::fabs(at.z - m.Ball().z)) return false;
  if (m.ManStaysBack(uint32_t(man))) return false;
  if (!asked && !wide_only && !(box - n.short_of_box_unordered_m <= float(forward) * m.Ball().x) && !(box_half <= std::fabs(m.Ball().z)))
    return false;

  const uint32_t passer = m.Excluded63020(side);
  const uint8_t mates = MatesInTheMiddle(m, n, side, man, int32_t(passer), forward, box);
  if (m.PositionOf(side, number) != kPositionNotCrowded && mates >= n.crowd_of_mates && n.crowd_across_m > std::fabs(at.z - m.Ball().z)) {
    if (!room || !RoomInTheCrowd(m, n, side, man, forward, at)) return false;
  }
  if (mates >= 1 && room && passer < kPlayers && box > float(forward) * m.Ball().x && !CanGetThere(m, n, side, man, passer, at)) return false;

  // Last: nobody behind the holder of the ball may be slower to the place up the line than he is.
  if (passer >= kPlayers) return true;
  if (!(box - n.short_of_box_for_passer_m > float(forward) * m.Ball().x)) return true;
  if (m.BallHolder() != passer) return true;
  const Vec3 target = {float(forward) * n.target_up_the_line_m + line, 0.0f, m.Ball().z};
  const Vec3& holder_at = m.Place(passer);
  const int32_t latest = _mm_cvttss_si32(_mm_set_ss(float(m.TicksToReach(passer, target)) * n.arrive_margin));
  const Ranking& list = m.RankedOfOtherWay(forward);
  const int other = side < 2 ? side ^ 1 : 0;
  for (uint32_t i = 0; i < kTeam; ++i) {
    const uint32_t opponent = uint32_t(list.entry[other * kTeam + i].man);
    if (opponent >= kPlayers) break;
    if (float(forward) * holder_at.x > float(forward) * m.Place(opponent).x) break;
    if (latest > m.TicksToReach(opponent, target)) return false;
  }
  return true;
}

}  // namespace pes::run_searches
