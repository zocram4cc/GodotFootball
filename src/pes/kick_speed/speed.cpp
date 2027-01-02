#include "speed.hpp"

#include <algorithm>

namespace pes::kick_speed {
namespace {

using kick::Direction;
using kick::Part;
constexpr const Numbers& n = kPes;

constexpr float kPercent = 100;
// PES mixes in percent, which is another last bit.
float Between(float worst, float best, float percent) { return (best - worst) * percent / kPercent + worst; }

bool IsChestKind(int kind) { return kind == 23 || kind == 24; }

// Straight ahead or so near to it that he need not swing across his body.
bool IsNearlyAhead(const Kick& kick) {
  if (kick.direction == Direction::kAhead || kick.direction == Direction::kPlus45) return true;
  return kick.direction == Direction::kMinus22 && !(kick.turned_from_target > n.turned_from_target);
}

float SettledBonus(float swinging_s) { return Rise(swinging_s, n.power.settled_s) * n.power.settled_bonus; }

float ClampedPoints(const Kick& kick) {
  return std::clamp(kick.kicking_power + SettledBonus(kick.swinging_s), n.power.least, n.power.most);
}

float PowerShare(float points) {
  const float share = points > n.power.steep_until ? Rise(points, n.power.above) * n.power.share_above + n.power.share_until : Rise(points, n.power.below);
  return share * share;
}

float LackingPower(const Kick& kick, float power, float most) {
  const auto& instep = n.instep;
  const float of_most = Rise(most, kick.has_momentum ? instep.of_most : instep.of_most_without_momentum);
  float lacks = kick.has_momentum ? instep.lacks : instep.lacks_without_momentum;
  if (kick.is_shot) lacks = lacks * (1 - Rise(kick.gauge, instep.gauge) * instep.made_good);
  return lacks * of_most * (1 - power);
}

// --- Kicks to the side

bool LosesSideways(Part part) {
  return part == Part::kInfront || part == Part::kInside || part == Part::kInstep || part == Part::kFalling || part == Part::kInfrontOrInside;
}

struct SidewaysLoss {
  Numbers::Sideways::Loss loss;
  bool goes_through;  // the ball leaves him forwards, or nearly
};
SidewaysLoss LossFor(const Kick& kick) {
  const auto& all = n.sideways;
  const auto& of = kick.has_momentum ? all.with : all.without;
  switch (kick.direction_now) {
    case Direction::kMinus135:
    case Direction::kPlus135: return {of.straight_across, false};
    case Direction::kMinus90:
    case Direction::kPlus90: {
      const Band& farther = kick.part == Part::kInstep ? all.farther_than_across_instep : all.farther_than_across;
      const float more = Rise(kick.turned_from_target, farther) * all.farther_than_across_loss;
      return {{more + of.across.worst, more + of.across.best}, false};
    }
    case Direction::kMinus45: return {of.slightly_across, true};
    case Direction::kMinus22:
    case Direction::kAhead:
    case Direction::kPlus45:
      // PES asks by the direction he chose, not by the one now.
      if (kick.direction == Direction::kMinus22 && kick.turned_from_target > n.turned_from_target) return {of.slightly_across, true};
      return {all.nearly_ahead, true};
    case Direction::kBehindPlus: return {all.backwards, false};
    default: return {all.ahead, true};  // kBehindMinus too
  }
}

// In percent.
float HowWellHeStrikesIt(const Kick& kick, float power, Dice& dice) {
  const auto& by = n.sideways;
  float well = float(dice.Roll(by.luck)) / by.luck_unit + power * by.by_power;
  constexpr int kLowDrive = 73;
  if (!kick.is_shot) well = float(dice.Roll(by.pass_luck)) / by.luck_unit + (power * by.pass_by_power + by.pass_least);
  else if (IsNearlyAhead(kick)) well = float(dice.Roll(by.shot_ahead_luck)) / by.luck_unit;
  else if (kick.kind == kLowDrive) well = well * by.low_drive + by.low_drive_least;
  return well * kPercent;
}

float KeptSideways(const Kick& kick, const Numbers::Sideways::Loss& loss, float well, float most) {
  const auto& all = n.sideways;
  const auto& of = kick.has_momentum ? all.with : all.without;
  const float by_direction = Between(loss.worst, loss.best, well);
  float of_speed = Between(of.of_speed.worst, of.of_speed.best, well);
  Band speeds = {Between(of.from.worst, of.from.best, well), of.to};
  if (kick.is_at_full_stretch) {
    of_speed = of_speed + all.stretched_loss;
    speeds = {speeds.from + all.stretched_speed, speeds.to + all.stretched_speed};
  }
  return 1 - Rise(most, speeds) * of_speed * by_direction;
}

// --- The ball that comes to him

float SpeedThatCounts(const Kick& kick) {
  // Here and below each pair stands in this order for PES's minss and maxss: which of the two a NaN leaves.
  return std::min(n.incoming.counts_most, std::max(kick.ball_speed * n.incoming.counts_ball, kick.meeting_speed));
}

// 1: he sends it straight back where it came from.
float HowMuchItIsSentBack(const Kick& kick) {
  const auto& in = n.incoming;
  const float by_ball = Rise(kick.ball_course_from_wanted, in.sent_back), by_body = Fall(kick.facing_from_wanted, in.turned);
  const float even = kick.row == 1 ? in.more_even_row_1 : kick.row == 2 ? in.more_even_row_2 : in.more_even;
  const float less = std::min(by_body, by_ball), more = std::max(by_body, by_ball);
  return Between(less, more, even * kPercent);
}

float KickOfComingBall(const Kick& kick, float most) {
  const auto& in = n.incoming;
  const float sent_back = HowMuchItIsSentBack(kick), coming = SpeedThatCounts(kick);
  return std::max((sent_back * in.least_share + in.least_share) * (most / in.own_part) + coming * in.returned, coming * in.returned / in.more_part * sent_back + most);
}

float HeaderOfComingBall(const Kick& kick, float most, Dice& dice) {
  const auto& in = n.incoming;
  const float sent_back = HowMuchItIsSentBack(kick);
  const float luck = float(dice.RollEitherSide(in.luck_sides)) / in.luck_unit;
  float returned = in.header - luck * (Fall(float(kick.heading), in.heading) * in.header_luck);
  if (kick.row == 0) returned = returned + in.header_backwards;
  else if (IsChestKind(kick.kind)) returned = returned + in.chest;
  const float coming = returned * SpeedThatCounts(kick);
  return std::max((most / in.own_part + coming) * (Sine(sent_back * kQuarterTurn) * in.header_more_share + in.header_least_share), coming / in.more_part * sent_back + most);
}

bool IsHammered(const Kick& kick, bool goes_through, float gain) {
  return gain > n.hammered.gain_more_than && goes_through && kick.part == Part::kInstep && !kick::IsStretchedKind(kick.kind) && !kick::IsBackwardKind(kick.kind) &&
         !kick::IsSidewaysKind(kick.kind);
}

float HammeredSpeed(const Kick& kick, float power_points, float most, Dice& dice) {
  const auto& h = n.hammered;
  float limit = kick.has_momentum ? h.limit : h.limit_without_momentum;
  if (kick.height_band >= 6) limit = limit + h.less_high;
  else if (kick.height_band >= 4) limit = limit + h.less_middle;
  else if (kick.height_band >= 2) limit = limit + h.less_low;
  const float power = Rise(power_points, {n.power.least, n.power.most});
  const float scatter = (1 - power * power) * h.scatter;
  return (float(dice.Roll(h.luck_sides)) * scatter / h.luck_unit + (limit - scatter) + most) * h.share;
}

// ---

float KeptWithoutRunUp(const Kick& kick, float power, bool hammered, float most, Dice& dice) {
  const auto& by = n.run_up;
  const auto& of = kick.has_momentum ? by.with : by.without;
  float loss = of.best;
  if (kick.is_shot) {
    const float luck = float(dice.Roll(by.luck_sides) - by.luck_middle) / by.luck_unit;
    loss = Between(of.worst, of.best, (luck + (power * by.by_power + by.least)) * kPercent);
  }
  loss = loss * Rise(most, of.of_most);
  if (hammered) loss = loss * by.hammered;
  return loss * Rise(kick.run_towards_target, of.run) + (1 - loss);
}

float KeptUnderPressure(int stronger_by, float most) {
  const float loss = Rise(most, n.opponent.of_most) * n.opponent.loss;
  return loss * Rise(float(stronger_by), n.opponent.stronger_by) + (1 - loss);
}

}  // namespace

bool HasMomentum(bool on_the_run, float swinging_s) { return on_the_run || swinging_s >= n.momentum_after_s; }

int SpeedRow(int kind, const Contact& contact) {
  constexpr uint16_t kSidelongHeader = 2197;  // clip head_y09_sidle_3_0_f270
  enum : int { kRowOfStretchedHeaders = 0, kRowOfSidelongHeaders = 1, kRowOfLongInside = 7, kRowOfVolleys = 9, kRowOfPokes = 11, kRowOfSoftKicks = 12, kRowOfSoftest = 13 };
  const kick::Technique& technique = kick::TechniqueOf(kind);
  int row = contact.clip == kSidelongHeader ? kRowOfSidelongHeaders : technique.speed_row;
  switch (kind) {
    case 42:  // with the inside, middle swing
    case 46:
      if (contact.height_band > 1) row = contact.direction == Direction::kPlus135 || contact.direction == Direction::kBehindPlus ? kRowOfSoftKicks : kRowOfPokes;
      break;
    case 60:  // with the inside, short swing, to either side
    case 61:
      if ((contact.direction == Direction::kMinus135 || contact.direction == Direction::kMinus90) && contact.ball_comes_fast) row = kRowOfSoftest;
      break;
    case 73:  // low drive with the instep
      if (contact.height_band >= 4) row = kRowOfSoftKicks;
      else if (contact.height_band > 1) row = kRowOfVolleys;
      break;
    case 84:  // with the heel
    case 85:
    case 87:
    case 88:
    case 90:
      if (contact.ball_comes_fast) row = kRowOfSoftKicks;
      break;
    case 103:  // curled with the outside
      if (contact.style >= kick::Style::kThroughPass2 && contact.style <= kick::Style::kHighPass) row = kRowOfLongInside;
      break;
  }
  if (kick::IsHeader(technique.part) && kick::IsStretchedKind(kind) && contact.direction != Direction::kAhead) row = kRowOfStretchedHeaders;
  return row;
}

int RowInTable(const Kick& kick) {
  constexpr int kRowOfSoftKicks = 12;
  const bool has_no_clip_of_its_own = kick.kind == 119 || kick.kind == 120;  // with the inside and with the heel
  return has_no_clip_of_its_own ? kRowOfSoftKicks : kick.row;
}

Answer SpeedsOf(const Kick& kick, Range allowed, Dice& dice) {
  auto [least, most] = allowed;
  const float power_points = ClampedPoints(kick), power = PowerShare(power_points);
  if (kick.part == Part::kInstep) most = most - LackingPower(kick, power, most);

  bool goes_through = false;
  if (LosesSideways(kick.part)) {
    const auto [loss, through] = LossFor(kick);
    goes_through = through;
    most = KeptSideways(kick, loss, HowWellHeStrikesIt(kick, power, dice), most) * most;
  }
  if (kick.with_weak_foot && !kick.is_header) most = std::min(Rise(float(kick.weak_foot_usage), n.weak_foot.usage) * n.weak_foot.more + n.weak_foot.most, most);

  const float without_ball = most;
  most = kick.is_header ? HeaderOfComingBall(kick, most, dice) : KickOfComingBall(kick, most);
  const float gain = most - without_ball;
  bool harder = false;
  if (kick.unknown_2924 && goes_through) most = Fall(most, n.bonus_2924_until) * n.bonus_2924 + most, harder = true;
  const bool hammered = IsHammered(kick, goes_through, gain);
  if (hammered) most = HammeredSpeed(kick, power_points, most, dice), harder = true;

  if (kick.is_open_play) {
    if (kick.part == Part::kInstep && IsNearlyAhead(kick)) most = KeptWithoutRunUp(kick, power, harder, most, dice) * most;
    if (kick.stronger_by) most = KeptUnderPressure(*kick.stronger_by, most) * most;
  }
  if (kick.is_header) most = std::min(IsChestKind(kick.kind) ? n.chest_most : n.header_most, most);
  constexpr int kWithTheSole = 86;
  if (kick.kind == kWithTheSole) least = 0;
  return {{least, most}, hammered};
}

}  // namespace pes::kick_speed
