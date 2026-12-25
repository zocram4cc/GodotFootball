#include "periods.hpp"

namespace pes::match_periods {
namespace {

Period ShootOutOrEnd(const KnockOutRules& rules) { return rules.has_shoot_out ? Period::kBreakBeforeShootOut : Period::kOver; }

}  // namespace

Period AfterTheBreak(Period period) {
  switch (period) {
    case Period::kBeforeTheMatch: return Period::kFirstHalf;
    case Period::kHalfTime: return Period::kSecondHalf;
    case Period::kBreakBeforeExtraTime: return Period::kExtraFirstHalf;
    case Period::kExtraHalfTime: return Period::kExtraSecondHalf;
    default: return period;
  }
}

bool IsLevel(Goals now, Goals first_match, bool away_goals_count) {
  if (now.home + first_match.home != now.away + first_match.away) return false;
  return !away_goals_count || now.home + 2 * first_match.home == first_match.away + 2 * now.away;
}

Period AfterSecondHalf(Goals now, Goals first_match, const KnockOutRules& rules) {
  if (!IsLevel(now, first_match, rules.away_goals_count)) return Period::kOver;
  return rules.has_extra_time ? Period::kBreakBeforeExtraTime : ShootOutOrEnd(rules);
}

Period AfterExtraTime(Goals in_extra_time, const KnockOutRules& rules) {
  if (in_extra_time.home != in_extra_time.away) return Period::kOver;
  // Level with goals: the away side's count double, so it has won.
  if (rules.away_goals_count_in_extra_time && in_extra_time.away != 0) return Period::kOver;
  return ShootOutOrEnd(rules);
}

}  // namespace pes::match_periods
