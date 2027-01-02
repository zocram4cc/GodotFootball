// May this man leave the man he marks to go at the one with the ball (0x140633710)? Asked when a second man is sent.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::may_leave_his_man {

inline float Wrap(float deg) {
  if (0.f <= deg) {
    if (!(deg < 360.f)) deg += -360.f;
  } else {
    deg += 360.f;
  }
  return deg;
}

// The difference folded to at most half a turn.
inline float Fold(float deg) {
  if (!(std::fabs(deg) <= 180.f)) deg -= (0.f <= deg ? 1.f : -1.f) * 360.f;
  return deg;
}

// `He` answers about the marker, his mark and the carrier.
template <class He>
bool May(He& he, const Numbers& n) {
  if (!he.HasAMark() || !he.HasACarrier()) return false;
  if (n.at_the_carrier_m > he.DistanceToTheCarrier()) return true;  // PES's jbe: a distance that is not a number goes on
  const float goal = he.GoalwardBearing();
  const float off = Fold(Wrap(he.TabledBearingToTheMark()) - goal);
  if (n.mark_ahead_deg > std::fabs(off)) return true;  // likewise
  const float to_mark = Wrap(he.CarrierToTheMark());
  const float to_me = Wrap(he.CarrierToMe());
  return std::fabs(Fold(to_me - to_mark)) > n.apart_deg;
}

}  // namespace pes::may_leave_his_man
