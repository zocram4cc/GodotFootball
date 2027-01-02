// Which way the goalkeeper's clearance goes, in degrees; -1 for none (0x142108630).
//
// A high ball with no aim given is cleared at once. Otherwise, in this order: a team mate far enough up whom no one stands before; a corner
// short of the other goal line; the best open way of a half circle in front.
#pragma once
#include <cmath>
#include <cstdint>

#include "angle.hpp"

namespace pes::keeper_clear_way {

template <typename World>
bool TheBallIsHigh(World& he, const ClearNumbers& n) {
  const float share = (he.HeightCm() / 100.0f + he.HeightCm() / 100.0f) / n.high_share;
  bool high = he.AimHeight() > share;
  // Here and below a value that is not a number takes the side PES's compare gives it.
  if (he.BallHeightNow() > share && he.BallSpeedUp() > 0.0f) high = true;
  uint8_t comes_down = he.BallFlag80();
  if (comes_down == 0 && he.BallWillPassClose()) comes_down = 1;  // else the byte stays 0
  if (he.BallUnknown04() > n.high_ball_m && comes_down == 0) high = true;
  return high;
}

// The high ball, no aim given: towards the corner of the other half, or straight on.
template <typename World>
float ClearsTheHighBall(World& he, const ClearNumbers& n) {
  const float ball_way = InOneTurn(he.BallWayDeg());
  const float facing_off = ShortWay(he.Facing() - ball_way);
  const float off_ball = std::fabs(facing_off);
  const float turned_off = std::fabs(ShortWay(he.Facing() - he.TurnedAimHeading(he.Sign() * n.half_turn_deg)));
  if (n.in_front_deg > off_ball && he.Speed() > n.moving_over && n.still_facing_deg > turned_off) {
    const float ball_z = he.BallZ(), my_z = he.MyZ();
    // Ball and keeper on the same side of the middle: straight on, or straight back; across it, neither.
    if (ball_z > 0.0f && my_z > 0.0f) return InOneTurn(0.0f - he.Sign() * n.in_front_deg);
    if (ball_z <= 0.0f && my_z <= 0.0f) return InOneTurn(n.half_turn_deg - he.Sign() * n.in_front_deg);
  }
  float way = he.TeamHeading();
  if (he.HalfLength() > std::fabs(he.AimX())) way = he.WayToGoalLine(uint8_t(uint32_t(int64_t(he.Sign()))) == 0xFF);
  const float off_team = he.Difference(he.TeamHeading(), way);
  const float wide = std::fabs(he.AimZ()), half = he.BoxZ();
  const float share = !(wide <= n.corner_in_m) ? (!(wide >= half) ? (wide - n.corner_in_m) / (half - n.corner_in_m) : 1.0f) : 0.0f;
  const float pull = (1.0f - share) * n.corner_pull_deg;
  float step = he.Component(way + n.corner_add_deg, 1.0f) * pull * he.Sign();
  const float excess = std::fabs(off_team);
  if (excess > pull) {
    const float over = excess - pull;
    return way + (std::fabs(step) > over ? he.Sign() * over : step);
  }
  if (!he.IsInHisBox()) return way;
  return (0.0f > off_team ? -1.0f : 1.0f) * pull + he.TeamHeading();
}

// One team mate: is the way to him open?
template <typename World>
bool ClearsToMan(World& he, int man, bool high, float& way, const ClearNumbers& n) {
  if (man == he.Me() || uint32_t(man) > 21) return false;
  if (he.IsGoalkeeper(man)) return false;
  const float dx = he.AimX() - he.ManX(man);
  if (dx * he.Sign() > 0.0f) return false;
  way = he.WayFromAimToMan(man);
  const float far = std::fabs(dx);
  if (n.man_ahead_at_least_m > far) return false;
  if (far > he.HalfLength()) return false;
  const float to_man = InOneTurn(he.WayFromMeTo(man));
  const float turn = std::fabs(ShortWay(to_man - he.Facing()));
  float limit = n.turn_limit_deg;
  if (he.BodyKind() == n.body_kind_slow) limit = n.turn_limit_slow_deg;
  else if (!he.HasAim()) limit = n.turn_limit_other_deg;
  if (turn > limit) return false;
  if (std::fabs(ShortWay(he.AimHeading() - to_man)) >= n.off_kick_way_deg) return false;
  he.PreparesTheCourseTest();
  if (he.Meeting(way, false, n.at_man_own, he.AimPoint()) != 0) return false;
  if (he.Meeting(way, true, n.at_man_theirs, he.AimPoint()) != 0 && !high) return false;
  const auto past = he.MovedFromAim(InOneTurn(way), n.past_man_m);
  return he.Meeting(way, true, n.past_man, past) == 0;
}

// The two corners of a line short of the other goal line; `way` keeps -1 if neither is open.
template <typename World>
void ClearsToCorner(World& he, bool high, float& way, const ClearNumbers& n) {
  float x = he.HalfLength() - n.short_of_line_m, z = he.HalfWidth(), first_z, second_z;
  if (he.AimHeading() >= n.half_turn_deg) {
    first_z = z * -1.0f;
    second_z = z;
    x *= -1.0f;
  } else {
    first_z = z;
    second_z = z * -1.0f;
  }
  const float first = he.WayFromAimTo(x, first_z);
  const float first_turn = std::fabs(ShortWay(InOneTurn(first) - he.Facing()));
  const float second = he.WayFromAimTo(x, second_z);
  const float second_turn = std::fabs(ShortWay(InOneTurn(second) - he.Facing()));
  way = n.none;
  const float speed = he.IsGoalkeeper(he.Me()) ? n.corner_speed_keeper : n.corner_speed;
  const Course at_corner{speed, n.corner_loft, n.corner_reach}, beyond{speed, n.beyond_loft, n.beyond_reach};
  // Open: our own cannot be met on the way, theirs only with a high ball, no farther out 15 m on, and at most one there.
  const auto corner_is_open = [&](float to) {
    he.PreparesTheCourseTest();
    bool open = he.MeetingAt(InOneTurn(to), false, at_corner, he.AimPoint()) == 0;
    if (he.MeetingAt(InOneTurn(to), true, at_corner, he.AimPoint()) != 0 && !high) open = false;
    const auto far = he.MovedFromAim(InOneTurn(to), n.beyond_m);
    if (std::fabs(he.AimZ()) > std::fabs(far.z) + n.beyond_wider_m) open = false;
    const int met = he.MeetingAt(InOneTurn(to), true, beyond, far);
    return uint32_t(met) <= 1 && open;
  };
  if ((n.first_corner_turn_deg > first_turn || high) && he.Sign() * he.MyZ() > he.FieldUnknown14() * -1.0f)
    if (corner_is_open(first)) way = first;
  if (!(n.first_corner_turn_deg > second_turn) && !high) return;
  if (!(he.FieldUnknown14() > he.Sign() * he.MyZ())) return;
  if (!corner_is_open(second)) return;
  if (0.0f > way) {
    way = second;
    return;
  }
  const float from_first = std::fabs(ShortWay(InOneTurn(first) - he.AimHeading()));
  const float from_second = std::fabs(ShortWay(InOneTurn(second) - he.AimHeading()));
  if (from_first > from_second) way = second;
}

// The open way of the half circle in front that turns least from where the kick was aimed.
template <typename World>
float ClearsIntoSpace(World& he, const ClearNumbers& n) {
  float best = n.none, best_off = n.half_turn_deg;
  for (int step = 0; step < n.sweep_steps; ++step) {
    const float way = he.SweepWay(float(step) * n.sweep_step_deg, n.sweep_start_deg);
    if (std::fabs(he.AimZ()) > he.BoxZ()) {  // wide: only back towards the middle
      if (!(he.AimSideSign() > 0.0f)) {
        if (n.sweep_start_deg > way || way > 270.0f) continue;
      } else if (!(way <= n.sweep_start_deg) && 270.0f > way) {
        continue;
      }
    }
    const float turn = std::fabs(ShortWay(InOneTurn(way) - he.Facing()));
    const float limit = he.Speed() > n.sweep_moving_over ? n.sweep_turn_limit_moving_deg : n.sweep_turn_limit_deg;
    if (turn > limit) continue;
    if (std::fabs(he.MyZ()) > he.FieldUnknown14() && n.off_centre_deg > he.OffTheCentre(way)) continue;
    he.PreparesTheSweepTest();
    if (he.MeetingAt(InOneTurn(way), false, n.sweep_own, he.AimPoint()) != 0) continue;
    if (he.MeetingAt(InOneTurn(way), true, n.sweep_theirs, he.AimPoint()) != 0) continue;
    const float off = std::fabs(ShortWay(InOneTurn(way) - he.AimHeading()));
    if (!(best_off > off)) continue;
    best = way;
    best_off = off;
  }
  return best;
}

template <typename World>
float ClearanceWay(World& he, const ClearNumbers& n = {}) {
  he.LooksUp();
  const bool no_aim = !he.HasAim();
  const bool high = TheBallIsHigh(he, n);
  if (no_aim && high) return ClearsTheHighBall(he, n);
  for (int i = 0; i < n.men; ++i) {
    float way = 0;
    if (ClearsToMan(he, he.TeamMate(i), high, way, n)) return way;
  }
  float way = n.none;
  ClearsToCorner(he, high, way, n);
  if (way >= 0.0f) return way;
  return ClearsIntoSpace(he, n);
}

}  // namespace pes::keeper_clear_way
