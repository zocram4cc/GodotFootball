#include "list.hpp"

#include <algorithm>
#include <cstdint>

namespace pes::carrier_list {

using namespace carrier_choice;

// Thoughts without a name in the choice: they are never judged there by kind.
enum : int { kHighBallFirstTime = 11, kSpecial = 12, kToHisTarget = 13, kWhoAsksForIt = 14, kFeint = 17 };

bool List::Has(int which) const { return std::find(kind, kind + count, which) != kind + count; }
void List::Add(int which) {
  if (!Has(which)) kind[count++] = which;
}

List OrderOf(const Moment& at) {
  List list;
  const auto add = [&](auto... kinds) { (list.Add(kinds), ...); };
  if (at.played_by_a_human) {
    add(kWhoAsksForIt, kKind24);
    return list;
  }
  if (at.another_has_the_ball) return list;
  if (at.is_goalkeeper) {
    add(kWhoAsksForIt, kKeeperPassesShort, kKeeperPasses, kKeeperClears);
    return list;
  }
  add(kPattern, kCoached, kShoot, kClear, kFeint, kWhoAsksForIt, kHighBallFirstTime, kSpecial);
  switch (at.plan) {
    case carrier_plan::kBreakthrough:
    case carrier_plan::kMiddleShot:
    case carrier_plan::kCurveShot:
      if (at.in_front && at.close) break;
      add(kPassInFrontOfGoal);
      if (at.holds_a_target) break;
      if (!(at.in_front && at.in_range) && !at.close) add(kPassIntoSpace);
      if (at.out_wide) add(kCross);
      add(kPassForward, kOneTwo);
      break;
    case carrier_plan::kPassThrough:
      add(kPassIntoSpace, kPassInFrontOfGoal);
      if (!at.through_ball_is_found || !at.holds_a_target) add(kPassForward, kOneTwo);
      break;
    case carrier_plan::kCross:
      if (at.before_the_box) add(kPassIntoSpace);
      add(kCross, kEarlyCross);
      break;
    case carrier_plan::kLong: add(kLongPass); break;
    case carrier_plan::kSideChange: add(kChangeSides); break;
    case carrier_plan::kShotPassFromGoal: break;
    case carrier_plan::kBehindTheLine: add(kToHisTarget); break;
    default:
      if (at.goes_on || at.close) break;
      add(kPassInFrontOfGoal, kPassIntoSpace);
      constexpr int kThroughOnGoal = 4;
      if (at.forward_before_one_two && at.attack != kThroughOnGoal) add(kPassForward);
      add(kOneTwo);
      if (at.attack != kThroughOnGoal) add(kPassForward);
  }
  if (at.plays_long) add(kLongPass);
  if (at.shorter_if_not_long && list.Has(kLongPass)) add(kPassIntoSpace, kOneTwo, kPassForward, kSafePass);
  if (at.needs_a_way_out) add(kCross, kSafePass);
  if (at.safe_pass_as_a_last_resort) add(kSafePass);
  return list;
}

bool MayActOnIt(const Thinking& thought, int frames_a_second, const Numbers& numbers) {
  for (const int at_once : {int(kHighBallFirstTime), int(kKeeperClears), int(kCoached), int(kPattern), int(kKind24)})
    if (thought.kind == at_once) return true;
  const int level = std::clamp(thought.team_level, 0, kLevels - 1);
  float waits = 0;
  if (!thought.played_by_a_human) {
    if (thought.act == Act::kPass || thought.act == Act::kClearance) waits = numbers.pass_waits[level];
    if (thought.act == Act::kDribble) waits = numbers.dribble_waits[level];
  }
  constexpr float kSixtieths = 60;
  const int frames = int(int64_t(float(frames_a_second) * (waits / kSixtieths)));
  if (frames == 0 || frames <= thought.frames_old) return true;
  if (thought.frames_with_ball > frames_a_second) return true;
  return thought.act == Act::kDribble && (!thought.has_a_dribble || thought.near_a_line);
}

}  // namespace pes::carrier_list
