// The order of the sums is PES's (0x1405E0C60, 0x1405E05C0, 0x1405E0180): another one rounds differently.
#include "support.hpp"

#include <algorithm>

#include "../bands.hpp"
#include "../part_of_the_way.hpp"

namespace pes::support {
namespace {

float BySetting(const Coach& coach) { return Rise(float(coach.support_range), {kLeastSetting, kMostSetting}); }
float Square(float x) { return x * x; }

// 0 at our own back line, 1 at theirs.
float UpThePitch(float x, const Lines& lines, float margin) { return Rise(x, {lines.our_back_line + margin, lines.their_offside_line - margin}); }

float WishedDistance(const Helper& h) {
  const float own_half = Fall(h.ball_x, {h.lines.our_back_line + kOwnHalfMargin_m, h.lines.their_offside_line - kOwnHalfMargin_m});
  const float ahead = Fall(h.from_attack, {kAhead, kBeside}), not_behind = Rise(h.from_own_goal, {kAhead, kBeside});
  const float before_the_box = Fall(h.ball_x, {h.touch_line * kNotBehindEnds, h.box});
  const float at_the_corner = Rise(h.ball_from_middle, {h.box_side - kCornerOfTheBox_m, h.box_side + kCornerOfTheBox_m}) *
                              Rise(h.ball_x, {h.box - kBeforeTheBox_m, h.box});
  const float distance = ahead * own_half * (h.coach.long_pass ? kLongPass_m : 0) + kNearest_m + BySetting(h.coach) * kBySupportRange_m + own_half * kInOwnHalf_m +
                         before_the_box * not_behind * kNotBehind_m + at_the_corner * kWideAtTheBox_m;
  return h.ball_height > kHighBall_m ? std::min(distance, kHighBallFarthest_m) : distance;
}

// How much it costs to be near the man on the ball.
float NearnessCosts(const Place& p, float up) {
  float near = p.carrier;
  if (p.counts_all) {
    if (p.wishes.wish_0) near += (1 - up) * (near * kNearWish0Deep) + near * kNearWish0;
    else if (p.wishes.wish_1) near += (1 - up) * (near * kNearWish1Deep);
    else if (p.all.ball_height > kHighBall_m) near *= kHighBallCosts;
    else if (!p.all.is_the_helper) near += (1 - up) * (near * kNearByOthersDeep) + near * kNearByOthers;
  }
  const float least = p.coach.long_pass ? kNearLongLeast : kNearShortLeast, most = p.coach.long_pass ? kNearLongMost : kNearShortMost;
  return PartOfTheWay(near * least, near * most, BySetting(p.coach));
}

float CrowdCosts(const Place& p) {
  float crowd = p.mates - p.himself - p.carrier;
  if (p.counts_all && !p.wishes.wish_0 && !p.wishes.wish_1 && p.all.ball_height > kHighBall_m) crowd *= kHighBallCosts;
  if (p.coach.long_pass) crowd *= kCrowdLong;
  return crowd;
}

bool KeepsAway(const Place& p) { return p.wishes.wish_2 && p.from_carrier_squared >= Square(kFar_m) && !p.keeps_far_place; }

float OpponentsCost(const Place& p) {
  float cost = p.all.opponents;
  const float angle = kCentreBackAngle + (p.all.counted_before ? kStaysAngle : 0), near = kCentreBackNear_m + (p.all.counted_before ? kStaysNear_m : 0);
  if (p.all.is_centre_back && p.all.from_carriers_look < angle && p.from_carrier_squared < Square(near))
    cost = p.all.opponents * kCentreBackCosts + p.all.opponents + p.all.lanes * kCentreBackCosts;
  if (KeepsAway(p)) return cost + p.all.opponents * kFarCosts;
  cost += p.all.lanes;
  if (p.wishes.wish_0) return PartOfTheWay(cost, cost * kUpFrontCostsWish0, UpThePitch(p.mans_x, p.lines, kWish0FromLines_m));
  return PartOfTheWay(cost, cost * kUpFrontCosts, UpThePitch(p.mans_x, p.lines, kFromLines_m));
}

}  // namespace

float HelpersDistance(const Helper& h) {
  if (!h.in_play) return kStopped_m;
  const float distance = WishedDistance(h);
  // The distance stands first in std::max: PES's maxss keeps one that is no number.
  if (h.comes_close) return std::max(distance + kClose_m, kLeastClose_m);
  if (h.wishes.wish_0) return std::max(distance + kWithWish0_m, kLeastWithWish0_m);
  return std::max(h.wishes.wish_1 ? distance + kWithWish1_m : distance, kLeast_m);
}

float CostOf(const Place& p) {
  const float up = UpThePitch(p.mans_x, p.lines, kFromLines_m);
  float crowd = CrowdCosts(p);
  if (KeepsAway(p)) crowd += crowd * kFarCosts;
  float cost = crowd + NearnessCosts(p, up);
  if (p.is_alone_for_tiki_taka) cost = PartOfTheWay(cost, cost * kAloneCosts, up);
  if (p.counts_all) cost += p.all.screened - p.all.screened_by_himself;
  return p.counts_all ? cost + OpponentsCost(p) : cost;
}

}  // namespace pes::support
