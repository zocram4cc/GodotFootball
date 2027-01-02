// Has he come to the next point of his way, and is that the end of it (0x140A76920)? The way's index moves on; the answer is yes only when the
// last point is reached: facing it, and (with his own offset) within a hand's breadth.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::path_step {

// World: see pes_adapter.cpp.
template <typename World>
float ReachAtPace(World& he, float reach, const Numbers& n) {
  if (he.HasClip() && he.IsClipOfKind6E540()) {
    const float kmh = he.PaceByPes();
    float share = 0.0f;
    if (!(kmh <= n.slow_kmh)) share = !(kmh >= n.touch_full_kmh) ? (kmh - n.slow_kmh) / (n.touch_full_kmh - n.slow_kmh) : 1.0f;
    const float own = share * n.touch_grows_by + n.touch_least_m;
    return own < reach ? own : reach;
  }
  const float kmh = he.PaceKmh();
  float share = 0.0f;
  if (!(kmh <= n.slow_kmh)) share = !(kmh >= n.full_kmh) ? (kmh - n.slow_kmh) / (n.full_kmh - n.slow_kmh) : n.reach_grows_by;
  const float own = share + n.reach_least_m;
  return own > reach ? own : reach;
}

// The current point counts as reached, `far` metres away.
template <typename World>
bool Reached(World& he, float far, const Numbers& n) {
  if (he.Count() - 1 != he.Index()) {
    he.MovesOn();
    return false;
  }
  const float within = n.arrived_m > far ? n.facing_arrived_deg : n.facing_deg;
  if (!(within > he.TurnedFromThePoint())) return false;
  const int action = he.Action();
  if (action == n.walking_action && he.IsWalkOfKind6E540() && he.Flag2C() != 0)
    return n.ends_within_touch_m2 > he.SquaredWithOffset();
  const int now = he.Action();
  if (now != n.action_63) {
    if (now != n.action_17) return true;
    if (he.Step608() - n.step_608_first >= n.step_608_count) return true;
  }
  return n.ends_within_m2 > he.SquaredWithOffset();
}

template <typename World>
bool HasArrived(World& he, const Numbers& n = {}) {
  float reach = he.AskedReach();
  if (he.Count() != 0 && he.Count() - 1 != he.Index()) reach = ReachAtPace(he, reach, n);
  if (!(reach > 0.0f)) return false;
  const float far = he.DistanceToPoint();
  if (reach > far) return Reached(he, far, n);

  if (!(he.Speed() > n.hundred_m / (he.TicksPerSecond() * n.walking_s) * n.moving_share)) return false;
  if (he.Count() <= 2 || he.Count() - 1 == he.Index()) return false;
  const float incoming = he.SegmentInto();
  const float outgoing = he.SegmentOutOf();
  const float to_point = he.WayToPoint();
  const float to_next = he.WayToNextPoint();
  if (!(std::fabs(he.Difference(incoming, to_point)) > n.corner_over_deg)) return false;
  const float off_next = std::fabs(he.Difference(to_point, to_next));
  const float off_corner = std::fabs(he.Difference(to_point, outgoing));
  const float one = 0.0f > off_corner ? -1.0f : 1.0f, other = 0.0f > off_next ? -1.0f : 1.0f;
  if (one != other) return false;
  if (!(n.next_within_deg > std::fabs(off_next))) return false;
  return Reached(he, far, n);
}

}  // namespace pes::path_step
