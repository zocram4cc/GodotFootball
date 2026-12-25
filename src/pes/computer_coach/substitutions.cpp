#include "substitutions.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "numbers.hpp"

namespace pes::computer_coach {
namespace {

using match_periods::Period;
constexpr const TiredNumbers& t = kTired;
constexpr const RatingNumbers& r = kRating;
constexpr const SwapNumbers& w = kSwap;

const TiredNumbers::Limits& LimitsOf(Role role) {
  switch (role) {
    case Role::kFullBack:
    case Role::kSideMidfielder: return t.on_the_sides;
    case Role::kDefensiveMidfielder:
    case Role::kCentralMidfielder: return t.in_the_centre;
    case Role::kAttackingMidfielder:
    case Role::kSecondStriker:
    case Role::kWinger:
    case Role::kStriker: return t.in_front;
    default: return t.others;
  }
}

enum class Line { kGoal, kDefence, kMidfield, kAttack, kNone };
Line LineOf(Position position) {
  if (position == Position::kGoalkeeper) return Line::kGoal;
  if (position <= Position::kRightBack) return Line::kDefence;
  if (position <= Position::kAttackingMidfielder) return Line::kMidfield;
  return position <= Position::kStriker ? Line::kAttack : Line::kNone;
}

uint8_t LineByPosition(Line needed, Line own) {
  // Rows: the line that is needed; columns: goalkeeper, defender, midfielder, forward.
  constexpr uint8_t kNearness[4][5] = {{4, 3, 2, 1, 0}, {0, 3, 2, 1, 0}, {0, 1, 2, 1, 0}, {0, 1, 2, 3, 0}};
  return needed == Line::kNone ? 0 : kNearness[int(needed)][int(own)];
}

uint8_t LineByAbility(Line needed, std::span<const uint8_t> can_play) {
  const auto can = [&](Position first, Position last) {
    for (int p = int(first); p <= int(last); ++p)
      if (can_play[p]) return true;
    return false;
  };
  switch (needed) {
    case Line::kGoal:
      if (can_play[int(Position::kGoalkeeper)]) return 3;
      [[fallthrough]];
    case Line::kDefence:
      if (can(Position::kCentreBack, Position::kRightBack)) return 2;
      return can(Position::kDefensiveMidfielder, Position::kRightMidfielder);
    case Line::kMidfield:
      if (can(Position::kDefensiveMidfielder, Position::kAttackingMidfielder)) return 2;
      return can(Position::kLeftWinger, Position::kStriker);
    case Line::kAttack:
      if (can(Position::kLeftWinger, Position::kStriker)) return 2;
      return can(Position::kCentralMidfielder, Position::kAttackingMidfielder);
    default: return 0;
  }
}

}  // namespace

uint32_t ChangesAllowedForTheTired(Readiness readiness, Period period, uint32_t minute, uint32_t changes) {
  if (period == Period::kFirstHalf) return 0;
  if (period != Period::kSecondHalf) return changes;
  switch (readiness) {
    case Readiness::kLate: return minute >= t.late_from_min ? changes * 2 / 3 : 0;
    case Readiness::kUsual:
      if (minute >= t.late_from_min) return changes * 2 / 3;
      return minute >= t.usual_from_min ? changes / 3 : 0;
    case Readiness::kEarly:
      if (minute >= t.early_all_from_min) return changes;
      return minute >= t.early_from_min ? changes * 2 / 3 : 0;
    default: return 0;
  }
}

bool IsMatchWinner(const Feats& feats) {
  if (feats.team_goals && feats.his_goals) {
    if (feats.his_goals == feats.most_goals) return true;
    if (float(feats.his_goals) >= float(std::min(feats.team_goals, t.goals_counted)) * t.good_part) return true;
  }
  return feats.team_assists && float(std::min(feats.team_assists, t.assists_counted)) * t.good_part <= float(feats.his_assists);
}

Tiredness WhenTired(const Tired& he) {
  const auto& limits = LimitsOf(he.role);
  int stamina = he.readiness == Readiness::kLate ? limits.late : he.readiness == Readiness::kEarly ? limits.early : limits.usual, score = limits.score;
  const bool is_in_form = float(t.best_form_of_all) * t.half <= float(he.form) + t.a_little && he.best_form <= he.form + 1;
  if (he.is_players_own_man || is_in_form) {
    score += he.is_players_own_man ? t.score_of_own_man : t.score_of_man_in_form;
    stamina = int(float(stamina) * t.half);
  }
  return {.stamina_at_most = std::clamp(stamina, 0, t.stamina_at_most), .score = score};
}

Rated Rate(const Reserve& he, Position needed, Period period) {
  const Line line = LineOf(needed);
  const bool may_be_super_sub = period >= Period::kSecondHalf && period <= Period::kExtraSecondHalf;
  return {.place = he.place,
          .is_his_position = he.position == needed,
          .can_play_there = needed <= Position::kStriker ? he.can_play[int(needed)] : uint8_t{0},
          .line_by_position = LineByPosition(line, LineOf(he.position)),
          .line_by_ability = LineByAbility(line, he.can_play),
          .is_super_sub = he.has_super_sub && may_be_super_sub,
          .rating = float(he.rating)};
}

bool IsBetter(const Rated& he, const Rated& other) {
  if (const int nearer = he.line_by_position - other.line_by_position; std::abs(nearer) > 1) return nearer > 0;
  const int abler = he.line_by_ability - other.line_by_ability;
  if (std::abs(abler) > 1) return abler > 0;
  if ((he.can_play_there != 0) != (other.can_play_there != 0)) return he.can_play_there != 0;
  const int stronger = int(he.rating - other.rating);
  if (std::abs(stronger) > r.much_stronger) return stronger > 0;
  if (he.is_super_sub > other.is_super_sub || abler > 0) return true;
  if (abler < 0) return false;
  if (std::abs(stronger) > r.stronger) return stronger > 0;
  if (he.is_his_position != other.is_his_position) return he.is_his_position > other.is_his_position;
  if (he.can_play_there != other.can_play_there) return he.can_play_there > other.can_play_there;
  return he.rating > other.rating;
}

bool WantsAnotherMan(const Pressure& at) {
  if (at.own_goals > at.other_goals) return false;
  if (at.period != Period::kHalfTime && at.period != Period::kSecondHalf) return false;
  uint32_t changes = 1;
  if (at.period == Period::kSecondHalf) changes = at.minute >= w.third_from_min ? 3 : at.minute >= w.second_from_min ? 2 : 1;
  if (at.changes_for_the_score >= changes) return false;
  if (at.own_goals == 0 && at.period == Period::kSecondHalf) return true;  // no goal yet: he does not ask how they play
  return at.own_goals < at.other_goals || at.own_unknown_6 <= at.other_unknown_6 / 2;
}

int ValueOfComingOn(const Exchange& men) { return men.comes_on_rating + (men.comes_on_as_super_sub ? w.super_sub : 0); }

int ValueOfStayingOn(const Exchange& men) {
  const float fresh = float(men.stamina) / w.all_stamina * w.by_stamina + w.without_stamina;
  const int value = int(int64_t(fresh * float(men.goes_off_rating + w.is_on_already)));
  if (men.goes_off_form >= men.comes_on_form) return value + (men.goes_off_form >= men.best_form - w.nearly_in_form ? w.nearly_in_best_form : w.not_in_worse_form);
  if (men.comes_on_form == men.best_form) return value - w.best_form_waits;
  return men.comes_on_form >= men.goes_off_form + w.nearly_in_form ? value - w.better_form_waits : value;
}

bool IsBetterSwap(const Swap& found, const Swap& so_far) {
  if (so_far.bench_place == Swap::kNobody || found.form > so_far.form) return true;
  if (so_far.form - found.form > 1) return false;
  if (found.gain > so_far.gain + w.clearly_more) return true;
  if (found.is_super_sub != so_far.is_super_sub) return found.is_super_sub;
  return found.value > so_far.value;
}

}  // namespace pes::computer_coach
