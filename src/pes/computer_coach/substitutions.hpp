// Whom the computer's coach changes, when, and for whom. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include <cstdint>
#include <span>

#include "../match_periods/periods.hpp"

namespace pes::computer_coach {

// A man's place in the line-up, as PES numbers it for his abilities.
enum class Position : int32_t {
  kGoalkeeper = 0,
  kCentreBack,
  kLeftBack,
  kRightBack,
  kDefensiveMidfielder,
  kCentralMidfielder,
  kLeftMidfielder,
  kRightMidfielder,
  kAttackingMidfielder,
  kLeftWinger,
  kRightWinger,
  kSecondStriker,
  kStriker,
};
inline constexpr int kPositions = 13;

// The same, seen by the coach who counts the tired: PES knows only ten.
enum class Role : int32_t { kGoalkeeper = 0, kCentreBack, kFullBack, kDefensiveMidfielder, kCentralMidfielder, kSideMidfielder, kAttackingMidfielder, kSecondStriker, kWinger, kStriker };

// How readily a coach changes tired men: a setting of the team's, or of the player's own line-up.
enum class Readiness : int32_t { kNever = 0, kLate = 1, kUsual = 2, kEarly = 3 };

// --- Tired men

// How many of the side's changes he may have used up by now. None in the first half.
uint32_t ChangesAllowedForTheTired(Readiness readiness, match_periods::Period period, uint32_t minute, uint32_t changes_of_the_match);

struct Feats {
  int his_goals, his_assists;
  int team_goals, team_assists;
  int most_goals;  // of one man of the side
};
// Whoever scored or prepared a good part of his side's goals stays on.
bool IsMatchWinner(const Feats& feats);

struct Tired {
  Role role;
  Readiness readiness;
  bool is_players_own_man;  // the one a person plays all match
  int form, best_form;      // 0 to 7; the best of the squad
};
// A man goes off when his stamina has come down to this, in per cent. The lower his score, the sooner.
struct Tiredness {
  int stamina_at_most, score;
};
Tiredness WhenTired(const Tired& he);

// --- Who comes on

struct Rated {
  int32_t place;             // on the bench, 11 and up
  uint8_t is_his_position;
  uint8_t can_play_there;    // 0 no, 1 somewhat, 2 well
  uint8_t line_by_position;  // how near his own line is to the one that is needed
  uint8_t line_by_ability;   // the same for the other positions he can play
  uint8_t is_super_sub;      // the skill; only from the second half on
  float rating;              // his overall there
};

struct Reserve {
  int32_t place;
  Position position;
  std::span<const uint8_t> can_play;  // for each position
  bool has_super_sub;
  int rating;                         // in the position that is needed
};
Rated Rate(const Reserve& he, Position needed, match_periods::Period period);
bool IsBetter(const Rated& he, const Rated& other);

// --- A better man for the score

struct Pressure {
  match_periods::Period period;
  uint32_t minute;                 // of the period
  int own_goals, other_goals;
  int own_unknown_6, other_unknown_6;  // INF: shots
  uint32_t changes_for_the_score;  // made before
};
bool WantsAnotherMan(const Pressure& at);

struct Swap {
  int bench_place = kNobody, place = kNobody;
  int form = 0, value = 0, gain = 0;
  bool is_super_sub = false;
  static constexpr int kNobody = 255;
};
struct Exchange {
  int comes_on_form, goes_off_form, best_form;
  int comes_on_rating, goes_off_rating;  // in the position of the man who goes off
  bool comes_on_as_super_sub;
  int stamina;  // of the man who goes off, per cent
};
int ValueOfComingOn(const Exchange& men);
int ValueOfStayingOn(const Exchange& men);
// Whether a swap found for another man of the bench is better than the one so far.
bool IsBetterSwap(const Swap& found, const Swap& so_far);

}  // namespace pes::computer_coach
