// Which way round him is the least dangerous? He looks in 72 directions, at 15 points along each up to 10 m, and keeps the direction
// whose points add up to the least danger, the near ones counting most. The higher the weight, the more the near ones count, and the more
// the direction he leans to is preferred.
#pragma once

#include <cmath>

#include "../carrier_memory.hpp"
#include "numbers.hpp"

namespace pes::dribble_ways {

using carrier::Vec3;

// an angle in degrees, brought one turn back into [0, 360)
inline float OneTurn(const Numbers& n, float angle) {
  if (0.f > angle) return angle + n.full_circle;
  if (!(angle < n.full_circle)) return angle + -n.full_circle;
  return angle;
}

// The lean is worked out once: it is his course, unless a man is about to run across it. Then it turns two thirds of the way to
// one of two points, by the side the man crosses to.
template <typename He>
void LeanAwayFromTheManRunningAcross(He& he, const Numbers& n, float course) {
  if (he.LeanWorkedOut()) return;
  he.SetLean(course);
  if (!(he.CrossingMan() <= n.last_player) || !he.LeanAllowed()) return;  // which byte of the thought this is: OPEN
  he.TakeTheCrossingMan();
  if (!(he.CrossingManSpeed() > n.crossing_speed)) return;
  if (!(n.facing_his_course > he.HisFacingApartFrom(course))) return;

  float angle = OneTurn(n, course);
  Vec3 mine = he.Place(), ahead = mine;
  he.Move(ahead, angle, n.path_ahead);
  Vec3 theirs = he.CrossingManPlace();
  const float ticks = float(uint32_t(int64_t(he.TicksPerSecond() * n.look_ahead + n.look_ahead)));
  Vec3 later = he.CrossingManAfter(ticks);
  if (!he.Cross(mine, ahead, theirs, later)) return;

  const float apart = he.AngleBetweenRuns(theirs, later, mine, ahead);
  const float size = std::fabs(apart);
  if (!(size > n.crossing_from) || !(n.crossing_to > size)) return;
  const float toward = he.AngleFromHim(he.SidePoint(0.f <= apart));
  float lean = he.Turn(course, toward);
  lean = lean * n.lean_twice;
  lean = lean / n.lean_thirds + he.Lean();
  he.SetLean(OneTurn(n, lean));
  he.SetLeanWorkedOut();
}

// What the lean takes off or adds to one point: every point costs `weight * 0.6`, a point toward the lean gets it back with distance.
template <typename He>
float LeanCost(He& he, const Numbers& n, float weight, float angle, float distance) {
  if (weight == 0.f) return 0.f;
  const float cost = weight * n.lean_cost;
  float back = 0.f;
  if (distance > n.standing_point) {
    float off = angle - OneTurn(n, he.Lean());
    if (std::fabs(off) > n.half_circle) off = off - (0.f <= off ? 1.f : -1.f) * n.full_circle;
    back = he.Sine(off + n.quarter_circle, distance) * cost / -n.falloff_length;
  }
  return cost + back;
}

template <typename He>
void FindTheLeastDangerousDirection(He& he, const Numbers& n, float course, float weight) {
  LeanAwayFromTheManRunningAcross(he, n, course);

  float sharpness = 0.f;
  if (n.weight_from < weight) sharpness = weight < n.weight_full ? (weight - n.weight_from) + (weight - n.weight_from) : n.weight_full;
  const float power = sharpness * n.power_near + n.power_span;

  he.SetBestDirection(-1.f);
  float best = 3.4028234663852886e+38f;
  for (int direction = 0; direction < n.directions; ++direction) {
    const float angle = OneTurn(n, float(direction) * n.full_circle / float(n.directions));
    float danger = 0.f;
    for (int point = 0; point < n.steps; ++point) {
      const float out = float(point + 1) * n.step;
      Vec3 at = he.Place();
      he.Move(at, angle, out);
      const float along = he.HalfLength() - std::fabs(at.x), across = he.HalfWidth() - std::fabs(at.z);
      const float inside = along < across ? along : across;
      const float at_least = n.line_margin < inside ? 0.f : n.off_pitch;
      const float lean = LeanCost(he, n, weight, angle, out);
      const float cost = he.DangerAt(at, weight) + lean;
      const float distance = out - n.step;
      const float counts = at_least > cost ? at_least : cost;
      danger = danger + counts * std::pow((n.falloff_length - distance) / n.falloff_length, power);
    }
    if (best > danger) {
      he.SetBestDirection(angle);
      best = danger;
    }
  }
}

}  // namespace pes::dribble_ways
