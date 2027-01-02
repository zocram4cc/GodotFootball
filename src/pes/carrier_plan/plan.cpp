#include "plan.hpp"

#include <algorithm>

namespace pes::carrier_plan {
namespace {

int Add(int chance, uint8_t ability, const Ability& gives) {
  const float above = float(ability) - gives.from;
  const float part = above <= 0 ? 0 : above < gives.over ? above / gives.over : 1;
  return chance + int(part * gives.most);  // each ability's share cut to a whole number by itself, as PES
}

}  // namespace

int BreakthroughChance(const Carrier& he, const Numbers& numbers) {
  const auto& n = numbers.breakthrough;
  int chance = he.dribbling_grade == 2 ? n.best_dribbler : he.listed.Has(kDoubleTouch) ? n.double_touch : 0;
  if (he.dribbling_grade == 1) chance = n.good_dribbler;
  else if (he.now.Has(kSpeedingBullet) || he.now.Has(kIncisiveRun) || he.now.Has(kMazingRun)) chance = n.run_style;
  chance = Add(chance, he.can.dribbling, n.dribbling);
  chance = Add(chance, he.can.speed, n.speed);
  chance = Add(chance, he.can.physical_contact, n.physical_contact);
  return std::min(chance, n.highest);
}

int MiddleShotChance(const Carrier& he, const Situation& at, const Numbers& numbers) {
  const auto& n = numbers.middle_shot;
  const Gifts& has = he.listed;
  int chance = has.Has(kMiddleShooting) || has.Has(kLongRanger) || has.Has(kKnuckleShot) || has.Has(kDroppingShot) || has.Has(kRisingShot) ? n.shooter : 0;
  if (at.attack == 2 || at.team_flag) chance += n.stage_2;
  chance = Add(chance, he.can.kicking_power, n.kicking_power);
  chance = Add(chance, he.can.finishing, n.finishing);
  return std::clamp(chance, n.lowest, n.highest);
}

int CurveShotChance(const Carrier& he, const Numbers& numbers) {
  const auto& n = numbers.curve_shot;
  int chance = (he.now.Has(kIncisiveRun) ? n.incisive_run : 0) + (he.now.Has(kLongRangeCurler) ? n.long_range_curler : 0);
  chance = Add(chance, he.can.kicking_power, n.kicking_power);
  chance = Add(chance, he.can.finishing, n.finishing);
  return std::clamp(chance, n.lowest, n.highest);
}

int CrossChance(const Carrier& he, const Numbers& numbers) {
  const auto& n = numbers.cross;
  int chance = 0;
  if (he.long_pass_grade == 1) chance = n.good_long_passer;
  else if (he.long_pass_grade == 2) chance = n.best_long_passer;
  else if (he.long_pass_grade < 1 && (he.long_build_up || he.now.Has(kCrossSpecialist) || he.now.Has(kEarlyCross) || he.now.Has(kPinpointCrossing))) chance = n.crosser;
  chance = Add(chance, he.can.kicking_power, n.kicking_power);
  chance = Add(chance, he.can.finishing, n.finishing);
  return std::clamp(chance, n.lowest, n.highest);
}

int LongChance(const Carrier& he, int room, const Numbers& numbers) {
  const auto& n = numbers.long_ball;
  int chance = 0;
  if (!he.long_build_up) {
    if (he.now.Has(kWeightedPass)) chance += n.weighted_pass_else;
    if (he.now.Has(kLowLoftedPass)) chance += n.low_lofted_pass_else;
  } else {
    chance = n.by_room[std::clamp(room, 0, 3)];
    if (he.now.Has(kLongBallExpert)) chance += n.long_ball_expert;
    if (he.now.Has(kWeightedPass)) chance += n.weighted_pass;
    if (he.now.Has(kLowLoftedPass)) chance += n.low_lofted_pass;
    if (he.long_pass_grade >= 1) chance += n.good_long_passer;
    if (he.long_pass_grade >= 2) chance += n.best_long_passer;
  }
  return Add(chance, he.can.lofted_pass, n.lofted_pass);
}

bool MayBreakThrough(const Situation& at, const Numbers& n) {
  // here and below `!(a > b)` and `!(a < b)` are PES's sides for a NaN
  return at.attack >= n.breakthrough.from_attack && (at.goal.in_range || at.up_the_pitch > at.box_line) && (!at.goal.in_front || at.goal.close) && !at.team_flag &&
         !(at.turned_away > n.turned_from_goal);
}

bool MayLookForTheShot(const Situation& at, bool shot_is_blocked, const Numbers& n) {
  constexpr int kWide = 3;
  if (at.attack >= n.middle_shot.before_attack) return false;
  if (at.goal.sector == kWide ? !(at.up_the_pitch >= at.box_line) : !at.goal.in_range) return false;
  return !shot_is_blocked && !(at.turned_away > n.turned_from_goal);
}

bool MayCurveIt(const Situation& at, bool on_his_side, const Numbers& n) {
  return at.attack >= n.curve_shot.from_attack && !(at.goal.angle > 0) && !at.team_flag && on_his_side;
}
bool HasTheCurl(const Carrier& he) { return he.listed.Has(kLongRangeCurler) || he.listed.Has(kIncisiveRun); }

bool MayPassThrough(const Situation& at, const Numbers& n) { return !at.goal.in_range && !(at.up_the_pitch > at.box_line - n.pass_through.before_the_box); }

bool TooEarlyToCross(const Carrier& he, const Situation& at, const EarlyCross& cross) {
  constexpr int kWide = 3;
  if (he.long_build_up || cross.attack_runs || at.team_flag || he.listed.Has(kPinpointCrossing)) return false;
  if (at.goal.beside_the_goal) return false;
  if (!cross.wide_of_the_box && at.goal.sector != kWide) return false;
  if (cross.clocks[0] > cross.limits[0] || cross.clocks[1] > cross.limits[1]) return false;
  return !he.listed.Has(kEarlyCross) && !cross.may_all_the_same;
}

int Draw(float moment, float plan_seed) {
  constexpr uint32_t kFactor = 757248739, kStep = 17683, kBits = 0x7FFFFFFF;
  constexpr float kToOne = 4.6566128730773926e-10f;  // 2^-31
  constexpr float kPercent = 100;
  const uint32_t next = (kStep - kFactor * uint32_t(int64_t(moment * plan_seed))) & kBits;
  return int(float(next) * kToOne * kPercent);
}

}  // namespace pes::carrier_plan
