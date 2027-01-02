// Every number is PES's (0x14050F7E0, 0x14050F0D0). The order of the sums is PES's too: another one rounds differently.
#include "chance.hpp"

#include <cmath>

#include "../angles.hpp"

namespace pes::referee {
namespace {

constexpr float kAttackerBehind_m = 5, kManOnTheBallBehind_m = 10, kAttackerBeside_m = 17;
constexpr float kDefenderBehind_m = 3, kDefenderBeside_m = 15, kDefenderBesideWhenBehind_m = 5;
constexpr float kInTheWay_deg = 70;
constexpr float kNearGoal_m = 35, kLaneNearGoal_deg = 50, kLane_deg = 60;
constexpr float kLaneLooksAt_m = 10, kLaneLooksAtWhenWavedOn_m = 5;
constexpr float kTooFarBack_m = 25;                           // behind the defenders' line
constexpr float kBeforeTheBox_m = 10, kBehindTheLine_m = 8;
// So many defenders, or so many more than attackers, are too many.
constexpr int kDefenders = 7, kSurplus = 4;
constexpr int kDefendersWhenClear = 6, kSurplusWhenClear = 2;  // and one more each if the lane is free; surplus one more up front

}  // namespace

bool CountsAsAttacker(Point he, Point ball, float forward, bool is_on_the_ball) {
  // PES asks each time for what leaves him out: a NaN stays in.
  return !(forward * ball.x - (is_on_the_ball ? kManOnTheBallBehind_m : kAttackerBehind_m) > he.x * forward) && !(std::abs(he.z - ball.z) > kAttackerBeside_m);
}

bool CountsAsDefender(Point he, Point ball, float forward) {
  const float beside = std::abs(he.z - ball.z);
  if (forward * ball.x - kDefenderBehind_m > he.x * forward) return false;
  if (forward * ball.x > he.x * forward && beside > kDefenderBesideWhenBehind_m) return false;
  return !(beside > kDefenderBeside_m);
}

bool StandsInTheWay(float direction_of_the_defender, float direction_of_the_goal) {
  return AngleBetween(direction_of_the_defender, direction_of_the_goal) < kInTheWay_deg;
}

bool IsNearGoal(Point ball, float goal_x) {
  const float x = ball.x - goal_x;
  return ball.z * ball.z + x * x < kNearGoal_m * kNearGoal_m;
}
float LaneHalfAngle(bool is_near_goal) { return is_near_goal ? kLaneNearGoal_deg : kLane_deg; }
float LaneLooksAt_m(bool already_waved_on) { return already_waved_on ? kLaneLooksAtWhenWavedOn_m : kLaneLooksAt_m; }

bool IsTooFarBack(const Place& at) { return at.forward * at.offside_line - kTooFarBack_m > at.ball.x * at.forward; }

bool IsUpFront(const Place& at) {
  const float ball = at.ball.x * at.forward;
  return std::abs(at.ball.z) < at.box_half_width && (ball > at.box_line - kBeforeTheBox_m || ball > at.forward * at.offside_line - kBehindTheLine_m);
}

bool IsOpen(const Look& look) { return look.is_up_front && !look.count.in_the_way && look.has_man; }

bool AreFewEnough(const Look& look, bool clear, bool already_waved_on) {
  int defenders = kDefenders, surplus = kSurplus;
  if (clear) defenders = kDefendersWhenClear + look.is_lane_free, surplus = kSurplusWhenClear + look.is_up_front + look.is_lane_free;
  if (already_waved_on) ++defenders, ++surplus;
  return look.count.defenders < defenders && look.count.defenders - look.count.attackers < surplus;
}

Touch KindOfTouch(unsigned pes_number) {
  switch (pes_number) {
    case 1: case 2: case 3: case 5: return Touch::kPassOrShot;
    case 4: case 10: case 11: case 12: case 13: return Touch::kLoose;
    case 6: case 7: return Touch::kDribble;
    default: return Touch::kOther;
  }
}

bool HasTheBall(Touch touch, bool was_theirs, bool nobody_or_theirs_on_the_ball) {
  switch (touch) {
    case Touch::kPassOrShot: return was_theirs;
    case Touch::kLoose: return true;
    case Touch::kDribble: return nobody_or_theirs_on_the_ball;
    default: return false;
  }
}

}  // namespace pes::referee
