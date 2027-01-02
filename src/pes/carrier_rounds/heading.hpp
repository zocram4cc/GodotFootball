// Where does his plan head? Each kind of plan names a place to make for and two more marks; PES turns these into one direction.
#pragma once

#include <cmath>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::carrier_rounds {

using carrier::Vec3;

// what the direction is worked out from; what the two marks and the last number mean to 0x14211C380: OPEN
struct Aim {
  Vec3 target, first, second;
  float share = 0.f;
};

template <typename He>
Aim AimOfThePlan(He& he, const Numbers& n, int plan, const Vec3& spot, const Vec3& made) {
  const float usual = (he.HalfLength() - n.goal_line_short) * he.Forward();
  const Vec3 me = he.Position();
  Aim aim;
  aim.target = {usual, 0.f, 0.f};
  switch (plan) {
    case 1:
    case 7:
      aim.target = made;
      aim.second = {0.f, 0.f, spot.z};
      aim.first = {made.x, 0.f, spot.z};
      break;
    case 2: {  // wide: the farther out he stands, the more
      aim.first = {usual, 0.f, me.z};
      aim.second = {usual - he.HalfLength() / n.third * he.Forward(), 0.f, me.z};
      const float out = std::fabs(me.z), from = he.AreaWidth(), to = he.HalfWidth();
      if (from >= out) aim.share = 0.f;
      else if (out >= to) aim.share = n.ramp_full;
      else aim.share = (out - from) / (to - from) + (out - from) / (to - from);
      break;
    }
    case 3: {  // ahead of himself, toward his side of the pitch
      aim.target = {he.Forward() * n.forward_metres + me.x, 0.f, 0.f};
      aim.second = {me.x, 0.f, (0.f > me.z ? -1.f : 1.f) * he.HalfWidth()};
      aim.first = {(aim.target.x - me.x) * n.first_mark_share + me.x, 0.f, 0.f};
      aim.share = n.ramp_full;
      break;
    }
    case 4: {
      aim.second = {usual - he.HalfLength() / n.third * he.Forward(), 0.f, me.z};
      const float length = he.HalfLength();
      aim.first = {((length - he.AreaLength()) * n.halve + he.AreaLength()) * he.Forward(), 0.f, me.z};
      aim.share = he.PlanSubKind() == 5 && !he.PlanFlag() ? n.ramp_full : n.deep_lean;
      break;
    }
    case 5:
    case 6: {
      aim.target = he.MiddleOfTheArea(plan == 5);
      const float side = plan == 5 ? (0.f > he.Forward() ? -1.f : 1.f) : he.SideOfHisGoal();
      aim.first = {me.x, 0.f, aim.target.z};
      aim.second = {me.x, 0.f, side * he.HalfWidth()};
      aim.share = n.halve;
      break;
    }
    case 8: {  // toward a man the plan names
      Vec3 man;
      if (he.PlaceOfThePlansMan(man)) {
        aim.target = man;
        aim.first = {man.x, 0.f, spot.z};
        aim.second = spot;
      } else {
        aim.second = spot;
        aim.first = {usual, 0.f, spot.z};
      }
      break;
    }
    default: break;
  }
  return aim;
}

template <typename He>
void HeadForThePlan(He& he, const Numbers& n) {
  he.LookUpHimAndHisSide();
  const Vec3 spot = he.Position(), made = he.PlaceMadeForThePlan(spot);
  const int plan = he.Plan();
  const Aim aim = AimOfThePlan(he, n, plan, spot, made);
  Aim asked = aim;
  if (uint32_t(plan - 1) > 7) asked.target = {};  // without a plan PES asks about the middle, but still keeps the usual target
  float angle = he.Direction(asked);
  if (0.f > angle) angle = angle + n.full_circle;
  else if (!(angle < n.full_circle)) angle = angle + -n.full_circle;
  if (!std::isfinite(angle)) angle = he.AngleTo({(he.HalfLength() - n.goal_line_short) * he.Forward(), 0.f, 0.f});
  he.SetDirection(angle);
  he.SetTarget(aim.target);
}

}  // namespace pes::carrier_rounds
