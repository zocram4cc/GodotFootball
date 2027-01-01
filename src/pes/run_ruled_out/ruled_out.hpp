// PES 0x14066DAD0, asked by the two chance runs (0x1406725F0 wide, 0x1406718F0): true rules it out. INF: it looks at a man ahead of
// the analysis' spot (+0x2482C): he has to be far enough from it, on the right side of it and turned to it, and at last there has to
// be no opponent near the point asked about.
#pragma once

#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::run_ruled_out {

template <class Man>
bool IsStandingRight(Man& he) {
  he.LookAtTheSpot();
  const float out = std::fabs(he.HisZ());
  if (out > he.BoxWidth() + kNumbers.wide_beyond_box) {
    if (out > kNumbers.widest) return false;
    if (kNumbers.apart_across_wide > std::fabs(he.SpotZ() - he.HisZ())) return false;
    if (out > std::fabs(he.SpotZ())) return false;
    const float way = he.AngleFromTheSpot();
    if (std::fabs(he.Turn(he.AttackHeading(), way)) > kNumbers.off_the_goal_way) return false;
  }
  const float x = he.HisX() - he.SpotX(), z = he.HisZ() - he.SpotZ();
  if (kNumbers.from_spot_squared > z * z + x * x) return false;
  he.LookUpTheDirection();
  if (he.Direction() * he.SpotX() > he.FieldDeep() - kNumbers.spot_short_of_end) return false;
  if (std::fabs(he.HisZ() - he.SpotZ()) > kNumbers.apart_across) return false;
  if (!he.IsAhead(he.SpotX(), he.HisX(), kNumbers.ahead_margin)) return false;
  he.KeepAngleFromTheSpot();
  if (std::fabs(he.Turn(he.AttackHeading(), he.KeptAngle())) > kNumbers.facing_the_spot) return false;
  return he.IsClearAhead(kNumbers.clear_ahead);
}

// The man 0x1405969B0 names: turned away from the way, he must be heading where the way leads.
template <class Man>
bool DoesTheMateAllowIt(Man& he) {
  he.LookUpTheMate();
  if (!(std::fabs(he.Turn(he.KeptAngle(), he.MatesHeading())) > kNumbers.off_the_goal_way)) return true;
  he.LookUpWhereTheMateGoes();
  if (kNumbers.mate_at_point_squared > he.MateToGoSquared()) return false;
  const float way = he.AngleMateGoes();
  return !(std::fabs(he.Turn(way, he.KeptAngle())) > kNumbers.mate_turned);
}

template <class Man>
bool IsLateRunAllowed(Man& he) {
  if (he.EventAge() > uint32_t(int64_t(he.TicksPerSecond() * kNumbers.late_age_s + kNumbers.rounding))) return false;
  if (he.FieldWide() > std::fabs(he.SpotZ())) return false;
  if (std::fabs(he.HisZ()) > std::fabs(he.SpotZ())) return false;
  if (kNumbers.spot_wide_margin_across > std::fabs(he.HisZ() - he.SpotZ())) return false;
  return he.IsClearAhead(kNumbers.clear_ahead_late);
}

// True unless 0x140A4E250 says no, or an opponent ahead of the line stands within the man's own way to the point plus 2 m.
template <class Man>
bool IsRuledOut(Man& he) {
  if (he.IsMarkedAsSuch()) return true;
  if (he.IsForced()) return true;
  if (he.DoesTheSideForbid()) return true;
  if (he.IsHeldByTheAi()) return true;
  if (!he.FindsTheMate()) return true;
  if (!IsStandingRight(he)) return true;
  if (!DoesTheMateAllowIt(he)) return true;
  const uint32_t age = he.MeasureEventAge();
  const float limit = he.TicksPerSecond() * kNumbers.event_age_s + kNumbers.rounding;
  if (age > uint32_t(int64_t(limit)) && !he.SeesRoom()) return true;
  if (he.IsLate() && !IsLateRunAllowed(he)) return true;
  if (!he.Asks14A4E250(kNumbers.ask_within)) return false;
  const float reach = he.FromThePoint() + kNumbers.reach_margin;
  he.ListTheOpponents();
  for (int k = 0; k < 11; ++k) {
    if (!he.IsAnOpponent(k)) continue;
    if (he.IsOpponentAhead(kNumbers.opponent_margin) && reach * reach > he.OpponentToPointSquared()) return false;
  }
  return true;
}

}  // namespace pes::run_ruled_out
