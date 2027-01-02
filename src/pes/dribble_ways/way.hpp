// Which of three ways does he take the ball: 6 (straight at the goal, a far check says yes), 5 (the sector before him is free of
// opponents) or 4 (anything else)? A man with a strict flag, or one already fast who would have to turn, gets 4 sooner.
#pragma once

#include <cmath>
#include <cstdint>

#include "angle.hpp"
#include "numbers.hpp"

namespace pes::dribble_ways {

// the signed turn from `from` to `to`, both in degrees
inline float TurnBetween(const Numbers& n, float to, float from) {
  float off = to - from;
  if (std::fabs(off) > n.half_circle) off = off - (0.f <= off ? 1.f : -1.f) * n.full_circle;
  return off;
}

// would a man running this fast have to turn more than this to go there?
template <typename He>
bool TooFastToTurn(He& he, const Numbers& n, float angle, float speed, float fast, float most) {
  const float heading = OneTurnOf(n, he.HeadingOfHisRun());
  const float off = TurnBetween(n, OneTurnOf(n, angle), heading);
  return speed > fast && std::fabs(off) > most;
}

template <typename He>
int ChooseTheWay(He& he, const Numbers& n, float course, float angle, float weight) {
  const float speed = he.MySpeed();
  he.LookAtHisRecord();
  // Here and below a value that is not a number takes the side PES's compare gives it.
  if (n.straight > std::fabs(he.Turn(he.AttackDirection(), angle)) && n.straight > std::fabs(he.Turn(course, angle)) &&
      0.f < he.Attack() * he.MyX() && he.FarCheckSaysYes(angle))
    return n.way_sure;

  const bool other_flag = he.SettingOneToThree();
  const bool strict = he.HisInfoSaysStrict() || other_flag;
  if (he.Level() == 1 && 0.f > he.HisAbility() && he.NearValue() * he.Attack() > he.HisAbility()) return n.way_no;

  if (strict) {
    const float from = OneTurnOf(n, course);
    const float off = TurnBetween(n, OneTurnOf(n, angle), from);
    if (std::fabs(off) > n.strict_angle) return n.way_no;
  } else {
    float attack = he.AttackDirection();
    if (0.f > attack) attack = attack + n.full_circle;
    else if (!(attack < n.full_circle)) attack = attack + -n.full_circle;
    const float off = TurnBetween(n, OneTurnOf(n, angle), attack);
    const float most = weight * n.percent * n.attack_per_weight / n.percent + n.attack_base;
    if (std::fabs(off) > most) return n.way_no;
  }
  if (he.NearSaysNo()) return n.way_no;

  const bool low = he.SomeoneValue() < 0 || he.Level() < 2;
  if (low && TooFastToTurn(he, n, angle, speed, n.slow_kmh, n.slow_turn)) return n.way_no;
  if (TooFastToTurn(he, n, angle, speed, n.fast_kmh, n.fast_turn)) return n.way_no;
  if (n.room_wanted > he.RoomFromHim(angle)) return n.way_no;

  he.PutThePointAhead(OneTurnOf(n, angle), n.step_ahead);
  const float reach = he.DistanceToThePredictedPoint(n.way_open, angle);
  if (reach * n.room_share > he.RoomFromThePoint(angle)) return n.way_no;

  he.TakeTheBall();
  const float my_speed = he.MySpeed();
  const float heading = he.HeadingOfHisRun();
  const float bearing = he.BallsWay();
  const float off = TurnBetween(n, OneTurnOf(n, angle), bearing);

  float length, half;
  if (strict) {
    length = n.strict_length > reach ? n.strict_length : reach;
    half = n.strict_half_angle;
  } else {
    const float along = he.Sine(std::fabs(he.Turn(angle, heading)) + n.quarter_circle, 1.f) * my_speed;
    float turned = std::fabs(off);
    if (turned <= n.off_from) turned = 0.f;
    else turned = !(turned >= n.off_to) ? (turned - n.off_from) / n.off_span : 1.f;
    float slow = 1.f;
    if (!(along <= n.pace_from)) slow = !(along >= n.pace_to) ? (along - n.pace_to) / n.pace_span : 0.f;
    const float behind = he.PointIsInside() ? 0.f : 1.f;
    const float sum = turned * n.length_per_share + reach + slow * n.length_per_share + behind * n.length_behind;
    length = n.length_least > sum ? n.length_least : sum;
    const float wide = slow * n.angle_per_slow + turned * n.angle_per_off + 0.f;
    half = wide > n.angle_most ? n.angle_most : (0.f > wide ? 0.f : wide);
    half = half + n.angle_base;
  }

  // the sector: half of it to each side, widened on the side the ball comes from
  float left = half * n.halve, right = left;
  const float size = std::fabs(off);
  if (!(0.f > off)) left = left > size ? left : size;
  else right = right > size ? right : size;
  he.LayTheSector(OneTurnOf(n, angle - left), OneTurnOf(n, angle + right), length);
  return he.NobodyInTheSector() ? n.way_open : n.way_no;
}

}  // namespace pes::dribble_ways
