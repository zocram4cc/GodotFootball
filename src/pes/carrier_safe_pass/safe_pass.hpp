// The thought of a safe pass (PES's rules): when the man on the ball wants to be rid of it, and to whom. No address of PES's here; `Man` is the man
// as pes_adapter.cpp shows him, and the answer is written through him. Every number is here.
#pragma once
#include <cstdint>

namespace pes::carrier_safe_pass {

struct Numbers {
  uint32_t in_the_second_ring = 1;  // more opponents than this in his second ring press him; one in the first always does
  float turned_away_deg = 135;      // one in the third ring presses him if he faces so far from where he is going
  float lane_angle_deg = 80;        // the way to the goal: a cone this wide, ...
  float lane_width_m = 3;           // ... and at least so wide, from him as far as the goal
};

inline constexpr Numbers kPes;

template <class Man>
void ThinkOfASafePass(Man& he, const Numbers& n = kPes) {
  bool pressed = true;  // in danger he is, whatever stands around him
  if (!he.IsInDanger()) {
    pressed = he.OpponentsInRing(0) > 0 || he.OpponentsInRing(1) > n.in_the_second_ring ||
              (he.OpponentsInRing(2) > 0 && he.FacesMoreThanFromHisCourse(n.turned_away_deg));
    if (he.TheWayToTheGoalIsFree(n)) return;  // nothing to be safe from
  }
  if (he.IsSafePassRuledOut()) return;
  const uint32_t to_feet = he.MateToPassTo();
  if (pressed) {
    const uint32_t into_space = he.MateToSendAway();
    if (he.IsAMate(into_space)) {
      he.PassIntoSpace(into_space);
      return;
    }
  }
  if (he.IsAMate(to_feet)) he.PassToFeet(to_feet);
}

}  // namespace pes::carrier_safe_pass
