#include "aim.hpp"

#include <cmath>

namespace pes::shot_aim {
namespace {

constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831855f;  // PES's degrees a radian, one float short of 57.29578f

// The bearing from `from` to (x, z) in degrees from 0 to 360; 0 when they are one place.
float BearingFrom(Match& m, const Vec3& from, float x, float z) {
  if (z == from.z && x == from.x) return 0.0f;
  float a = m.ArcTangent(x - from.x, z - from.z);
  if (0.0f > a) a += kTwoPi;
  return a * kDegreesPerRadian;
}
float InTurn(float a) {
  if (0.0f > a) return a + 360.0f;
  return a < 360.0f ? a : a - 360.0f;
}
float DistanceFlat(const Vec3& a, const Vec3& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dz * dz + dx * dx);
}

// The goal's middle, moved a step behind the line when he is by the line and wide of the goal.
Vec3 Middle(Match& m, const Vec3& from, const Numbers& n) {
  float x = m.GoalLine();
  if (!m.AttacksUpward()) x = -x;
  if (m.GoalHalfWidth() >= std::fabs(from.z)) {
    const float way = m.AttackDirection();
    if (way * from.x >= m.GoalLine() - n.wide_of_the_goal_by) x += way;
  }
  return {x, m.GoalHeight() * 0.5f, 0.0f};
}

// The share the points are drawn in by the level.
float DrawnShare(int level, const Numbers& n) {
  const float f = float(level);
  if (!(float(n.level_none) < f)) return 1.0f;
  if (!(f < float(n.level_full))) return 0.0f;
  return (f - float(n.level_full)) / -float(n.level_full);
}

// The keeper's say: how far he will be off the way to the point, against its length.
void WeighTheKeeper(Match& m, int side, const Vec3& from, const Point& point, float& score, const Numbers& n) {
  for (int k = 0; k < int(kTeamSize); ++k) {
    const int player = side * int(kTeamSize) + k;
    if (uint32_t(player) >= kPlayers) continue;
    const float ticks = float(uint32_t(int64_t(m.FpsAsFloat() * n.keeper_seconds + 0.5f)));
    Vec3 at{};
    if (!m.PlaceSoon(uint32_t(player), ticks, at)) continue;
    Vec3 on_way{};
    m.NearestOnWay(on_way, from, point.at, at);
    if (0.0f > on_way.y) continue;
    const float off = DistanceFlat(at, on_way), along = DistanceFlat(from, on_way);
    if (m.RoleOf(side, k) != 0) continue;
    if (n.keeper_near > m.DistanceToo(at, from)) continue;
    score = off / m.GoalHalfWidth() / along;
  }
}

// How much a shot that way asks him to turn from where he faces.
float TurnShare(float way, float faces, const Numbers& n) {
  float off = way - faces;
  if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
  off = std::fabs(off);
  if (n.turn_full >= off) return 1.0f;
  if (off >= n.turn_none) return 0.0f;
  return (off - n.turn_none) / -n.turn_span;
}

void Score(Match& m, uint32_t shooter, const Vec3& from, Point& point, const Numbers& n) {
  const float way = m.AttackDirection(), line = m.GoalLine(), half = m.GoalHalfWidth();
  const float to_point = BearingFrom(m, from, point.at.x, point.at.z);
  const float distance = DistanceFlat(from, point.at);
  const float far_post = BearingFrom(m, from, line * way, half * way);
  const float near_post = BearingFrom(m, from, line * way, -(half * way));
  if (far_post > to_point || to_point > near_post) return;

  float score = 1.0f;
  float bearing = InTurn(to_point);
  const Vec3 him = from;
  const int ticks = int(int64_t(m.FpsAsFloat() * n.lane_seconds + 0.5f));
  if (!m.LaneIsBlocked(him, bearing, distance, n.lane_angle, n.lane_width, true, ticks, 0, 0xFFFFFFFF))
    WeighTheKeeper(m, shooter < kTeamSize ? 1 : 0, from, point, score, n);

  const Vec3 start = from;
  const float reach = m.Distance(from, point.at) * n.second_reach_share_num / n.second_reach_share_den;
  const Vec3 part = m.Part(from, point.at, reach);
  m.LookAtTeam(shooter >= kTeamSize);
  float second = m.BearingTo(from, part);
  const float length = DistanceFlat(from, part);
  if (m.LaneIsBlocked(from, second, length, n.second_angle, n.second_width, false, 0, 0, 0xFF0000FF)) score += n.second_bonus;

  const float share = TurnShare(m.WayTo(start, point.at), m.ShooterFaces(), n);
  point.score = share * share * score;
}

}  // namespace

Vec3 AimPoint(Match& m, uint32_t shooter, const Vec3& from, const Numbers& n) {
  if (shooter >= kPlayers) return {0.0f, 0.0f, 0.0f};
  m.LookAtShooter();
  const Vec3 middle = Middle(m, from, n);
  m.Distance(from, middle);  // PES asks and does not use it
  const float drawn = m.GoalHalfWidth() / n.drawn_in * DrawnShare(m.Level(), n);
  Point points[2]{};
  points[0].at = points[1].at = middle;
  points[0].at.z = (m.GoalHalfWidth() - n.ball) * (m.AttackDirection() * -n.post_share) - drawn;
  points[1].at.z = m.AttackDirection() * n.post_share * (m.GoalHalfWidth() - n.ball) - drawn;
  for (Point& point : points) Score(m, shooter, from, point, n);
  m.Sort(points);
  return points[0].at;
}

}  // namespace pes::shot_aim
