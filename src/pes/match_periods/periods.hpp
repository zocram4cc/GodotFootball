// The parts of a match and what follows each. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

namespace pes::match_periods {

// PES's numbers. Halves are odd; the break after each is one more.
enum class Period : int32_t {
  kBeforeTheMatch = 0,
  kFirstHalf = 1,
  kHalfTime = 2,
  kSecondHalf = 3,
  kBreakBeforeExtraTime = 4,
  kExtraFirstHalf = 5,
  kExtraHalfTime = 6,
  kExtraSecondHalf = 7,
  kBreakBeforeShootOut = 8,
  kShootOut = 9,
  kOver = 10,
  kNone = 11,  // INF
};

// The half that a kick-off begins. (The shoot-out has its own way in.)
Period AfterTheBreak(Period period);

struct KnockOutRules {
  bool has_extra_time, has_shoot_out;
  bool away_goals_count, away_goals_count_in_extra_time;  // in the second match of two
};
struct Goals {
  int home, away;
};

// Whether two matches together are level. In this one the home side plays at home, so its goals of the first match were scored away.
bool IsLevel(Goals now, Goals first_match, bool away_goals_count);

Period AfterSecondHalf(Goals now, Goals first_match, const KnockOutRules& rules);
Period AfterExtraTime(Goals in_extra_time, const KnockOutRules& rules);

}  // namespace pes::match_periods
