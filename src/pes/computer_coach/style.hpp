// How much a side of the computer's risks: decided by its coach at every stoppage. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>

#include "../match_periods/periods.hpp"

namespace pes::computer_coach {

enum class Style : int32_t { kOnlyDefends = 0, kDefends = 1, kBalanced = 2, kAttacks = 3, kOnlyAttacks = 4 };

// What the match is about for this side.
enum class Occasion : int32_t {
  kOrdinary = 0,
  kTable = 1,       // INF: the last round of a group, where another match counts too
  kMustWin = 2,     // INF
  kFirstLeg = 3,
  kSecondLeg = 4,
  kBornAttacker = 5,  // the coach's own nature, whatever the match
  kBornDefender = 6,
};

struct Score {
  int own = 0, others = 0;
};

// The match as this coach sees it.
struct Situation {
  match_periods::Period period;
  uint32_t minute;             // of the period
  int periods_begun;           // INF: 0 in the first half, 1 in the second, 2 and 3 in extra time, 4 the shoot-out, 5 none yet
  Score now, first_leg;
  bool is_second_leg, away_goals_count, away_goals_count_in_extra_time;
  bool is_at_home;
  float advantage;             // how much stronger his side is, in PES's team strength
  bool another_match_counts;   // INF
};

// PES's layout; his plan for this match.
struct Plan {
  int32_t side;
  Occasion occasion;
  uint8_t knows_the_occasion, unknown_09[3];
  Style style;
  int32_t place_in_table;  // INF
  uint32_t first_half_until, second_half_until;  // minutes: when he goes over to balance, and when he plays for the result
};

// A number from 0 to below `n`.
using Draw = int (*)(void* dice, int n);
struct Dice {
  Draw draw;
  void* state;
  int Below(int n) const { return draw(state, n); }
};

// How far ahead his side is, two matches together. An away goal that would decide it counts as one goal more.
int Lead(const Situation& at);

void ChooseStyle(Plan& plan, const Situation& at, const Dice& dice);

}  // namespace pes::computer_coach
