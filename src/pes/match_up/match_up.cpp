// What the man told to face the carrier does (0x1406295A0), in the order PES asks: the first rule that answers wins, and if none does he
// stands off unless somebody covers him. docs/re/pes-re-defensive-shape.md 17.
#include "match_up.hpp"

#include <algorithm>
#include <cmath>

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(14062AC40) X(140A40BD0) X(140A604D0) X(140A602E0) X(140A74DB0) X(140A74EC0) X(140A6CE10) X(140A55D40) X(14062AEC0) X(140A71540)            \
  X(14043A020) X(140481B00) X(140439F50) X(14042D470) X(140A6C6D0) X(140A51D50) X(140A6E050) X(140A6E1C0) X(140A6E150) X(140A6E5E0)            \
  X(140A6E340) X(140A6E3F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::match_up {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

// Where things lie (the rest is in defence_memory.hpp). What the names marked INF are called is read from their use here.
constexpr uint64_t kTeamSpecialScene = 0x140;    // INF: 1 in some scene or drill
constexpr uint64_t kTeamQueuedOrders = 0x278;    // an order that waits, kOrderPlaceBytes a man
constexpr uint64_t kTeamMustPress = 0xB716;      // INF
constexpr uint64_t kTeamMustHold = 0xB70C;       // INF
constexpr uint64_t kTeamFullAttack = 0xB8A2;     // the attack level is all forward
constexpr uint64_t kTeamHeldBack = 0xB8C4;       // a byte a man (INF)
constexpr uint64_t kTeamHunted = 0xB8D0;         // INF: the opponent the team goes for
constexpr uint64_t kAnalysisListBackward = 0x229B4, kAnalysisListForward = 0x22B9C;  // both teams' men along the pitch, a way of attack each
constexpr uint64_t kAnalysisHeldFrames = 0x259CC;  // INF: how long the ball has been so
constexpr uint64_t kAnalysisStandOff = 0x24C68;    // a byte a side (INF)
constexpr uint64_t kThinksPressGoesOn = 0x1404, kThinksAim = 0x1414;  // INF; the point he makes for
constexpr uint64_t kBodyOrderFrames = 0x6B8;       // INF: how long he has been at his order
constexpr uint64_t kDoingEnd = 0x22, kDoingSide = 0x40;  // INF: the frame his motion is over; 2 on one of its ways
constexpr uint64_t kMainTraining = 0x3B0, kTrainingIsOn = 0x9C, kTrainingPlayersAction = 0xA0 + 0xE4BC;  // tutorialNone.md, playersAction

constexpr int kGoalKick = 3;                   // the restart, as restart/restart.hpp numbers them; the ball's event names it too
constexpr int kPass = 1;                       // the ball's event
constexpr int kLevelPressesAtAll = 4;          // what 0x140A604D0 is asked
constexpr int kPressingSetting = 6, kPressAggressive = 0, kPressConservative = 1;
constexpr float kWalking = 0.6944444f;         // m/s: how PES smooths a man's run

bool TouchIsDone(const Running& does) { return does.flags >> 22 & 1; }  // INF, these two bits
bool KickIsDone(const Running& does) { return does.flags >> 9 & 1; }
template <typename T>
T OfMotion(const Running& does, uint64_t what) { return At<T>(AddressOf(does) + what); }

}  // namespace

float FacingTheCarrier::DistanceToBall() const { return std::sqrt(At<Distances>(analysis_ + kAnalysisBallDistances).Squared(me_)); }

FacingTheCarrier::FacingTheCarrier(PesState& s, uint64_t teams, uint32_t player)
    : Match(s, teams, SideOf(player)),
      me_(player),
      team_(TeamOf(side_)),
      body_(Body(player)),
      forward_(float(At<int8_t>(team_ + kTeamForward))) {}

float FacingTheCarrier::Frames(float seconds) { return float(uint32_t(int64_t(FpsAsFloat() * seconds + 0.5f))); }

int FacingTheCarrier::Level() {
  int32_t level;
  pes::Call(s_, pes_fn_140A40BD0, team_, AddressOf(level));
  return level / 100;
}

// With play stopped he goes to his place, but not at a goal kick; the goal kick's pass he goes after.
std::optional<Order> FacingTheCarrier::OutOfPlay() {
  const uint64_t event = Event(0);
  const bool goal_kick = At<int32_t>(event + kEventRestart) == kGoalKick;
  if (Play() != kInPlay && !(goal_kick && At<int32_t>(match_ + kMatchRestart) == kGoalKick)) return kBasePosition;
  if (goal_kick && At<int32_t>(event) == kPass) return kPress;
  return std::nullopt;
}

// A tutorial can order every computer man about.
std::optional<Order> FacingTheCarrier::Drill() const {
  const uint64_t training = At<uint64_t>(Main() + kMainTraining);
  if (!training || !At<uint8_t>(training + kTrainingIsOn)) return std::nullopt;
  switch (At<int32_t>(training + kTrainingPlayersAction)) {
    case 1: return kBlock;
    case 2: return kCover;
    case 3: return kPress;
    case 4: return kDelay;
    default: return std::nullopt;
  }
}

// His motion reaches for the ball and has not got there.
bool FacingTheCarrier::IsStillToTouchTheBall(const Running& does) {
  const int motion = does.motion;
  return pes::Call<bool>(s_, pes_fn_140A6E150, motion) || (pes::Call<bool>(s_, pes_fn_140A6E5E0, motion) && !TouchIsDone(does)) ||
         (pes::Call<bool>(s_, pes_fn_140A6E340, motion) && !KickIsDone(does));
}

// A team-mate about to touch the ball holds him; one who already presses near it is remembered.
std::optional<Order> FacingTheCarrier::Teammates() {
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = Man(k);
    if (!IsPlayer(man) || !IsOnThePitch(man) || man == me_) continue;
    const Running& does = MotionOf(man);
    if (IsStillToTouchTheBall(does)) {
      const uint32_t began = uint32_t(Now()) - does.frame;
      if (!(At<uint32_t>(Event(0) + kEventFrame) > began) && does.frame < does.contact_frame) return kDelay;
    }
    const uint64_t body = Body(man);
    if (At<int32_t>(body + kMotionAction) == kPress && kPes.presses_near_the_ball > Between(BallToMeet(), PositionOf(body))) teammate_presses_ = true;
  }
  return std::nullopt;
}

// The carrier cannot do anything: he has played the ball out of reach of his own motion, or he is down.
std::optional<Order> FacingTheCarrier::CarrierCaught() {
  if (!IsPlayer(carrier_)) return std::nullopt;
  const Running& does = MotionOf(carrier_);
  const int motion = does.motion;
  if (pes::Call<bool>(s_, pes_fn_140A6E050, motion) || pes::Call<bool>(s_, pes_fn_140A6E1C0, motion)) {
    if (kPes.caught_within_squared > SquaredBetween(BallToMeet(), PositionOf(body_)) && float(does.frame) > float(does.contact_frame)) {
      const uint16_t end = OfMotion<uint16_t>(does, kDoingEnd);
      if (end != 0 && float(end) > Frames(kPes.caught_seconds) + float(does.frame)) return kPress;
    }
  }
  if (IsOutOfIt(does.motion) || Staggers(does.motion)) return kPress;
  return std::nullopt;
}

bool FacingTheCarrier::IsAmongTheFirst(int men) const {
  const uint64_t list = analysis_ + (At<int8_t>(team_ + kTeamForward) > 0 ? kAnalysisListForward : kAnalysisListBackward);
  for (int k = 0; k < men; ++k)
    if (At<Nearest>(list + sizeof(Nearest) * Man(k)).player == me_) return true;
  return false;
}

// Whoever is clearly nearer the ball goes to it.
std::optional<Order> FacingTheCarrier::RaceForTheBall() {
  if (!IsPlayer(holder_) && !pes::Call<bool>(s_, pes_fn_140A6CE10, Event(0), 1, 0)) return std::nullopt;
  const float his = Between(BallToMeet(), Position(carrier_)), mine = Between(BallToMeet(), PositionOf(body_));
  const float by = IsPlayer(holder_) ? kPes.nearer_by : kPes.nearer_by_loose;
  if (his > mine + by || (kPes.at_the_ball > mine && his > mine)) return kPress;
  return std::nullopt;
}

// What the team's switches and settings say, before his own situation.
std::optional<Order> FacingTheCarrier::TeamCalls() {
  if (At<uint32_t>(team_ + kTeamHunted) == carrier_) return kPress;
  if (teammate_presses_) return kDelay;
  if (IsOrdered(kGegenpress)) return kPress;
  if (At<uint8_t>(team_ + kTeamFullAttack) && IsAmongTheFirst(kPes.all_out_men)) return kPress;
  if (At<int32_t>(analysis_ + kAnalysisHeldFrames) > Fps() * kPes.ball_held_seconds && kPes.ball_close > DistanceToBall()) return kPress;
  const float ball = Deep(BallToMeet()), me = Deep(PositionOf(body_));
  if (MyOrder() != kPress) {
    if (ball > -FieldAt(kFieldBoxLine) && ball - kPes.past_him > me && At<uint8_t>(analysis_ + kAnalysisStandOff + side_) != 0) return kDelay;
  }

  const bool marks_him = IsOrdered(kTightMarking, carrier_);
  const bool chases = At<uint8_t>(team_ + kTeamChasesTheGame) != 0;
  const uint64_t line = team_ + kTeamLines + kLineBytes * NumberOf(me_);
  if ((chases || marks_him) && At<int32_t>(line) != 0 && At<uint8_t>(team_ + kTeamHeldBack + NumberOf(me_)) == 0) return kPress;
  if ((marks_him && !IsPlayer(holder_)) || Level() == kPes.top_level) {
    if (ball > kPes.ball_high - FieldAt(kFieldBoxLine)) return kPress;
  }
  // A person plays this side and steers another man: he waits for that man, unless he marks the carrier.
  if (pes::Call<bool>(s_, pes_fn_140A55D40, Pads(), side_, 1) && !pes::Call<bool>(s_, pes_fn_14062AEC0, Pads(), me_) && !marks_him) return kDelay;
  if (At<int32_t>(team_ + kTeamAttackLevel) >= kAllForward) {
    if (ball > me && since_ < uint32_t(Fps() * kPes.recent_seconds)) return kPress;
    if (!IsPlayer(holder_) && At<int32_t>(line) != 0) return kPress;
  }
  return std::nullopt;
}

// What he does already is kept.
std::optional<Order> FacingTheCarrier::OwnAction() {
  if (MyOrder() == kDelay) {
    if (OfMotion<uint8_t>(MotionOf(me_), kDoingSide) == 2) return kDelay;
  } else if (MyOrder() == kPress) {
    if (At<uint8_t>(Think(me_) + kThinksPressGoesOn)) return kPress;
    if (At<uint32_t>(body_ + kBodyOrderFrames) < uint32_t(int64_t(FpsAsFloat() * kPes.press_tired_seconds + 0.5f))) return kPress;
  }
  return std::nullopt;
}

// The ball or he near our back line, within the box's width.
bool FacingTheCarrier::IsByOurBox() {
  const float line = forward_ * At<float>(analysis_ + kAnalysisOffsideLines + kOffsideLineBytes * side_) + kPes.by_our_box;
  const float half_width = FieldAt(kFieldBoxHalfWidth);
  const Vec3 &ball = BallToMeet(), &me = PositionOf(body_);
  return (line > Deep(ball) && half_width > std::abs(ball.z)) || (line > Deep(me) && half_width > std::abs(me.z));
}

// Running fast with his point far off his heading he stands off; and can he take the ball from a man who has just played it?
std::optional<Order> FacingTheCarrier::Chances() {
  by_our_box_ = IsByOurBox();
  const bool high_ball = At<float>(ball_ + 4) > kPes.high_ball;

  // The goalkeeper with the ball is gone at; so is a man shooting within reach.
  if (IsPlayer(holder_)) {
    if (At<int32_t>(TeamOf(Opposite(side_)) + kTeamPositions + 4 * NumberOf(holder_)) == 0) return kPress;
    if (kPes.shot_within > DistanceToBall() && MotionOf(carrier_).motion == kShoots) return kPress;
  }

  if (MyOrder() != kPress) {
    Vec3 room;
    const Vec3& runs = At<Vec3>(pes::Call<uint64_t>(s_, pes_fn_140A6C6D0, body_, AddressOf(room), kWalking / FpsAsFloat()));
    const float speed = pes::Call<float>(s_, pes_fn_14042D470, std::sqrt(runs.z * runs.z + runs.x * runs.x));
    if (!(kPes.turning_speed.from > speed)) {
      const float slow = Fall(speed, kPes.turning_speed);
      float off = Bearing(PositionOf(body_), At<Vec3>(Think(me_) + kThinksAim)) - Facing(body_);
      if (std::abs(off) > 180) off -= (0.0f > off ? -1.0f : 1.0f) * 360;
      if (std::abs(off) > slow * kPes.turn_more_slow + kPes.turn_at_speed) return kDelay;
    }
  }

  // Frames he is at the ball before the carrier, against what the moment asks.
  const float third = FieldAt(kFieldHalfLength) / 3;
  const float deep = Fall(Deep(BallToMeet()), {third * -2, -third});
  const float lead = At<Distances>(analysis_ + kAnalysisBallTimes).Squared(carrier_) - At<Distances>(analysis_ + kAnalysisBallTimes).Squared(me_);
  constexpr float kPercent = 100;
  float margin = deep * kPercent * kPes.deep_margin / kPercent;
  const int pressing = Tactic(kPressingSetting);
  if (pressing == kPressConservative || At<uint8_t>(team_ + kTeamHeldBack + NumberOf(me_)) != 0) margin += Frames(kPes.tight_seconds);
  if (by_our_box_) margin += Frames(kPes.box_seconds);
  if (MyOrder() == kPress) margin -= Frames(kPes.box_seconds);
  if (high_ball) margin = std::max(margin, Frames(kPes.box_seconds));

  const Running& his = MotionOf(carrier_);
  const int motion = his.motion;
  if ((pes::Call<bool>(s_, pes_fn_140A6E150, motion) || pes::Call<bool>(s_, pes_fn_140A6E3F0, motion)) &&
      !(pes::Call<bool>(s_, pes_fn_140A6E5E0, motion) && !TouchIsDone(his)) && !(pes::Call<bool>(s_, pes_fn_140A6E340, motion) && !KickIsDone(his))) {
    const float facing = pes::Call<float>(s_, pes_fn_140481B00, body_ + kMotionFacing, pes::Call<float>(s_, pes_fn_140439F50, analysis_, me_));
    if (kPes.facing_him > facing && lead > margin) return kPress;
  }

  const float him_off = Between(BallToMeet(), Position(carrier_)), me_off = Between(BallToMeet(), PositionOf(body_));
  if (him_off > kPes.carrier_off_the_ball && him_off + kPes.as_near_as_him > me_off) return kPress;
  if (pes::Call<bool>(s_, pes_fn_140A51D50, teams_, Opposite(side_))) return kDelay;

  // The third setting of Pressing decides here, on its own.
  if (pressing != kPressAggressive && pressing != kPressConservative) {
    if (since_ >= uint32_t(Fps() * kPes.recent_seconds)) return kDelay;
    return forward_ * BallNow().x > kPes.beyond_halfway ? kPress : kDelay;
  }
  return std::nullopt;
}

// Ball-side of him but far off the line from the ball to our goal: he gets back onto it first.
std::optional<Order> FacingTheCarrier::OffTheLine() {
  const int8_t forward = At<int8_t>(team_ + kTeamForward);
  reference_ = pes::Call<float>(s_, pes_fn_140A71540, analysis_, int(uint8_t(forward)));
  const float half = FieldAt(kFieldHalfLength);
  const Vec3 our_goal{forward == -1 ? half : -half, 0, 0};
  const float to_our_goal = Bearing(BallToMeet(), our_goal);
  if (kPes.own_goal_near_squared > SquaredBetween(BallNow(), our_goal)) reference_ = to_our_goal;

  const Vec3 &ball = BallToMeet(), &me = PositionOf(body_);
  if (Deep(ball) > Deep(me) && Deep(ball) - kPes.past_by > Deep(me)) {
    const float nearness = Fall(SquaredBetween(ball, me), kPes.beside_squared);
    const float mine = Bearing(ball, me);
    if (pes::Call<float>(s_, pes_fn_14043A020, reference_, AddressOf(mine)) > nearness * kPes.off_line_more + kPes.off_line) return kDelay;
  }
  return std::nullopt;
}

// Whether a team-mate with that order is one who covers.
bool FacingTheCarrier::Covers(int number, int32_t order) const {
  switch (order) {
    case kBasePosition: return At<int32_t>(team_ + kTeamAttackLevel) >= kAllForward;
    case kCover:
    case kDelay:
    case kPassCourseCut: return true;
    case kMark:
      if (At<int32_t>(team_ + kTeamAttackLevel) >= kAllForward && At<uint8_t>(team_ + kTeamHeldBack + number) == 0) return true;
      return At<int32_t>(team_ + kTeamQueuedOrders + kOrderPlaceBytes * number) == kCover;
    default: return false;
  }
}

// He goes in only when a team-mate stands near the ball on the goal's side of it, or stands off beside him.
Order FacingTheCarrier::IsCovered() {
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = Man(k);
    if (!IsPlayer(man) || !IsOnThePitch(man) || man == me_) continue;
    if (std::sqrt(NearestTo(me_).Squared(man)) >= kPes.cover_near) continue;
    const uint64_t body = Body(man);
    const int32_t order = At<int32_t>(body + kMotionAction);
    if (!Covers(k, order)) continue;

    float cone = MyOrder() == kPress ? kPes.cover_cone_pressing : 0;
    const float box_line = FieldAt(kFieldBoxLine);
    const float deep = Rise(Deep(BallToMeet()), {kPes.cover_deep.from - box_line, kPes.cover_deep.to - box_line});
    if (by_our_box_) cone = kPes.cover_cone_by_our_box;
    const float radius = deep * kPes.cover_radius_more + kPes.cover_radius;
    const Vec3 &ball = BallToMeet(), &his = PositionOf(body);
    if (radius * radius < SquaredBetween(his, ball)) continue;
    const float bearing = Bearing(ball, his);
    if (cone + kPes.cover_cone > pes::Call<float>(s_, pes_fn_14043A020, reference_, AddressOf(bearing))) return kPress;
    if (order == kDelay) return kPress;
  }
  return kDelay;
}

int32_t FacingTheCarrier::Answer() {
  carrier_ = pes::Call<uint32_t>(s_, pes_fn_14062AC40, AddressOf(me_), teams_);
  if (At<uint8_t>(team_ + kTeamSpecialScene) == 1)
    return kPes.at_his_depth > std::abs(At<float>(Think(me_) + kThinksAim + 8) - PositionOf(body_).z) ? kPress : kBasePosition;
  if (const auto order = OutOfPlay()) return *order;
  if (const auto order = Drill()) return *order;

  int32_t level;
  pes::Call(s_, pes_fn_140A40BD0, team_, AddressOf(level));
  if (!pes::Call<bool>(s_, pes_fn_140A604D0, AddressOf(level), kLevelPressesAtAll)) return kDelay;
  const int32_t queued = At<int32_t>(team_ + kTeamQueuedOrders + kOrderPlaceBytes * NumberOf(me_));
  if (queued == kDelay || queued == kPress) return queued;

  if (const auto order = Teammates()) return *order;
  if (!IsPlayer(At<uint32_t>(team_ + kTeamGoesForTheBall))) return kDelay;
  if (const auto order = CarrierCaught()) return *order;
  if (At<uint8_t>(team_ + kTeamMustPress)) return kPress;
  if (At<uint8_t>(team_ + kTeamMustHold)) return kDelay;

  since_ = pes::Call<uint32_t>(s_, pes_fn_140A74EC0, Events(), match_);
  // A team at its most aggressive hunts early in a half.
  if (At<int32_t>(team_ + kTeamDefends) == kMostAggressive) {
    const uint32_t minute = pes::Call<uint32_t>(s_, pes_fn_140A74DB0, match_);
    const int period = At<int32_t>(match_ + kMatchPeriod);
    const bool early = (period == 1 && minute < uint32_t(kPes.early_minute)) || (period == 3 && minute < uint32_t(kPes.early_minute_second_half));
    if (early && IsAmongTheFirst(kPes.early_men)) return kPress;
  }

  holder_ = LastTouch();
  if (!IsPlayer(carrier_)) return kDelay;
  if (const auto order = RaceForTheBall()) return *order;
  if (const auto order = TeamCalls()) return *order;
  if (const auto order = OwnAction()) return *order;
  if (const auto order = Chances()) return *order;
  if (const auto order = OffTheLine()) return *order;
  return IsCovered();
}

}  // namespace pes::match_up
