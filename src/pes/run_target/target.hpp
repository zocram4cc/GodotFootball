// Where a run from `from` to `to` really leads (PES 0x1405976D0): its way is turned towards a limit the caller gives, by a share that
// depends on what speaks for turning, and then cut to the pitch.
#pragma once

#include <cmath>

#include "numbers.hpp"

namespace pes::run_target {

inline float PlusOrMinus(bool plus) { return plus ? 1.f : -1.f; }

inline float WithinATurn(float degrees) {
  if (!(0.f > degrees)) return degrees < kNumbers.turn || degrees != degrees ? degrees : degrees - kNumbers.turn;
  return degrees + kNumbers.turn;
}

// The difference brought to within half a turn.
inline float TheShortWay(float difference) {
  if (!(std::fabs(difference) > kNumbers.half_turn)) return difference;
  return difference - PlusOrMinus(!(0.f > difference)) * kNumbers.turn;
}

// With a limit that is not his side's heading: all or nothing, by whether he and the target are on the same side of the spot.
template <class Man>
float ShareTowardsAnotherLimit(Man& he) {
  he.LookUpHisZ();
  const float his = PlusOrMinus(!(0.f > he.SpotZ() - he.HisZ()));
  const float targets = PlusOrMinus(!(0.f > he.ToZ() - he.HisZ()));
  if (his != targets) return 1.f;
  const float heading = he.Heading();
  const float difference = TheShortWay(he.Way() - WithinATurn(heading));
  return he.MeasureAgainstTheLimit(heading) > std::fabs(difference) ? 1.f : 0.f;
}

template <class Man>
float ShareTowardsTheHeading(Man& he) {
  if (he.IsRoleKind(kNumbers.role_kind_2)) return 0.f;
  if (he.AsksFirstReason() || he.AsksSecondReason()) return kNumbers.share_more + kNumbers.share_base;
  if (!he.AsksThirdReason()) return 0.f + kNumbers.share_base;
  const float across = std::fabs(he.SpotZ() - he.FromZ());
  float part = 1.f;
  if (!(kNumbers.short_from >= across))
    part = !(across >= kNumbers.long_from) ? (across - kNumbers.long_from) / (kNumbers.short_from - kNumbers.long_from) : 0.f;
  return part * kNumbers.share_more + kNumbers.share_base;
}

template <class Man>
bool Build(Man& he) {
  he.LookUpHisSide();
  if (kNumbers.least_ahead > (he.ToX() - he.FromX()) * he.Direction()) return false;
  he.MeasureTheWay();
  const float share = he.Limit() != he.Heading() ? ShareTowardsAnotherLimit(he) : ShareTowardsTheHeading(he);
  const float rest = TheShortWay(he.Limit() - he.Way());
  he.Turned(WithinATurn(he.Between(he.Way(), he.Limit(), std::fabs(rest) * share)));
  he.AskAboutTheTurnedWay();
  he.GoFarThatWay();
  he.CutBack();
  he.KeepOnThePitch();
  return true;
}

}  // namespace pes::run_target
