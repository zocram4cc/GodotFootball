// Which grade, 1 to 8, does a man get for a point? PES's 0x140678990, asked by 0x140677700; what the grades stand for: OPEN.
// It looks at whether an opponent is within 9 m of the point, how he, the ball and the point line up, and how close the two teams'
// marked men are.
#pragma once

#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::approach_grade {

using carrier::Vec3;

inline float WrapTurn(const Numbers& n, float off) {  // to half a turn either way
  if (std::fabs(off) > n.half_circle) off = off - (0.f <= off ? 1.f : -1.f) * n.full_circle;
  return off;
}
inline float WrapOnce(const Numbers& n, float angle) {
  if (!(0.f <= angle)) return angle + n.full_circle;
  if (!(angle < n.full_circle)) return angle + -n.full_circle;
  return angle;
}
inline float SquaredOnTheGround(const Vec3& a, const Vec3& b) {
  const float z = a.z - b.z, x = a.x - b.x;
  return z * z + x * x;
}

template <typename He>
bool IsAnOpponentNearThePoint(He& he, const Numbers& n, const Vec3& point) {
  const int first = he.OtherTeamOfHim() * 11;
  for (int k = 0; k < 11; ++k) {
    const uint32_t man = uint32_t(first + k);
    if (man <= n.last_player && he.Playing(man) && n.near_squared > SquaredOnTheGround(he.PlaceOf(man), point)) return true;
  }
  return false;
}

// the first part: 1 held or lined up, 4 turned away from the ball, else 3
template <typename He>
int GradeByHisLine(He& he, const Numbers& n, bool near, float to_point, float ball_to_point) {
  if (he.State() == n.held_state && he.ThoughtKind() == n.held_kind) return 1;
  const float between = WrapTurn(n, ball_to_point - to_point);
  if (!(n.same_way <= std::fabs(between))) {
    const float kept = WrapOnce(n, WrapOnce(n, he.HisKeptDirection() + n.half_circle));
    const float off = WrapTurn(n, kept - to_point);
    if (!(n.facing_across <= std::fabs(off))) return 1;
  }
  if ((he.Flags() & n.turned_flag) && near && he.FacingOffTheBallsWay() > n.turned_far) return 4;
  return 3;
}

template <typename He>
int GradeTheMan(He& he, const Numbers& n, const Vec3& point) {
  if (he.Flags() & n.forced_flag) return n.forced;
  const float to_point = he.AngleFromHim(point), ball_to_point = he.AngleFromTheBall(point);
  const bool near = IsAnOpponentNearThePoint(he, n, point);
  int grade = GradeByHisLine(he, n, near, to_point, ball_to_point);

  const uint32_t theirs = he.MarkedManOfTheOtherTeam();
  if (he.IsTheMarkedManOfHisTeam() && he.State() == n.held_state && theirs <= n.last_player) {
    he.TakeTheOtherMan(theirs);
    if (!(n.close_squared <= he.SquaredFromHimToTheOtherPlace()) && !(n.soon <= he.HowSoon(theirs)) &&
        !(n.alike <= he.ApartFromTheOtherMan()))
      return 5;
  }

  const uint32_t flags = he.Flags();
  if (flags & n.high_flags) {
    if (near) return 6;
    return grade > 2 ? 2 : grade;
  }
  if (flags & n.side_flag) {
    const float ahead = he.DirectionValue();
    float x = ahead;
    const float room = x - he.DirectionValueBehind();
    if (!he.AttackIsTheOtherWay()) x = -x;
    const float dx = point.x - x, dz = point.z - 0.f;
    bool close = room > dz * dz + dx * dx;
    if (!close) {
      const uint32_t mate = he.ManNamedFor();
      close = mate <= n.last_player && n.mate_squared >= SquaredOnTheGround(point, he.PlaceOf(mate));
    }
    if (near && close) return 6;
    return grade > 2 ? 2 : grade;
  }
  if (!near && (flags & n.turned_flag)) grade = 0;
  if (he.CallersValue() > 0.f) ++grade;
  return grade;
}

}  // namespace pes::approach_grade
