// Where PES chooses between the things the man on the ball could do: reads what choice.hpp asks for out of PES's match. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-carrier-ai.md 3.2, 4.2, 4.3.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../better_play.hpp"
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../play_log.hpp"
#include "choice.hpp"
#include "thoughts.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A604D0) X(14063D8A0) X(14063E960) X(140A3E190) X(140A3E940) X(140A4EDF0) X(140A4C820) X(140A4C7A0) \
  X(140439E50) X(140439FE0) X(140A6E450) X(140A6E0F0) X(140A6E3C0) X(140A6E4B0) X(140A6E580) X(140A57800) X(140A638C0) X(140A62FE0) X(140A60300) \
  X(14063DE20) X(140A4F720) X(140A627E0) X(14063E3A0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_choice;
using pes::AngleBetween;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kMatchKind = 0x1775;
constexpr int kInPlay = 1, kPlay2 = 2, kSetPiece = 3;  // INF
constexpr uint8_t kPractices[] = {3, 9, 10};           // INF: kinds of match without passes and clearances
constexpr uint64_t kTeamKicker = 0x7C, kMotionFacing = 0x554;
constexpr uint64_t kInfoAction = 0x01;
constexpr uint64_t kAnalysisBallExpected = 0x2482C, kAnalysisBearings = 0x228D4, kBearingsOfAMan = 0x58, kBearings = 0x16A8;  // INF, the last
constexpr int kOneTouchShoot = 11, kOneTouchPass = 12, kPinpointCrossing = 14, kHeight = 0x31;
constexpr int kEverybodyPlaysFirstTime = 20;  // of the things a team's level allows

// Where the parts of PES's thinking man lie that this choice reads.
constexpr uint64_t kManHimself = 0x1C, kManSenses = 0x78, kManView = 0xEC, kManAttack = 0x32B0, kManCourse = 0x3380, kManThoughts = 0x3E20, kManDoing = 0x41E4, kManPlans = 0x32C0,
                   kManDribble = 0x4204;
constexpr uint64_t kViewInDanger = 0x31C1;


class Choice {
 public:
  Choice(PesState& s, uint64_t man, uint64_t teams)
      : s_(s), at_(man), me_(At<Himself>(man + kManHimself)), senses_(At<Senses>(man + kManSenses)), teams_(teams), team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), me_.side)),
        motion_(Call<uint64_t>(s, pes_fn_140A48A10, Main(), Me())), thoughts_(At<Thoughts>(man + kManThoughts)), match_(At<uint64_t>(Main() + kMainMatch)) {}

  int Make() {
    int otherwise = kNothing;
    for (uint32_t nth = 0; nth < kNothing; ++nth) {
      const int kind = nth < thoughts_.count ? thoughts_.kind[nth] : kNothing;
      if (kind >= kNothing) break;
      if (Of(kind).act == Act::kNone) continue;
      const int instead = Judge(kind, otherwise);
      if (instead != kNothing) return instead;
    }
    return otherwise;
  }

  void Note(int kind) const {
    const Pressed& pressed = PressureOnHim();
    int open = 0;
    for (int mate = 0; mate < kTeamSize; ++mate) open = std::max({open, MatesPasses().to_feet[mate].openness, MatesPasses().into_space[mate].openness});
    pes::play_log::Chose(int(Me()), {.kind = kind, .tick = int32_t(At<uint32_t>(match_ + kMatchFrame)), .room = pressed.room, .near = int32_t(pressed.within[0]), .open = open, .stage = Attack(),
                                    .plan = At<Plans>(at_ + kManPlans).chosen});
  }

 private:
  static constexpr int kNext = kNothing;

  // What is done if it stops here: the thought itself, another one in its place, or kNext to look on.
  int Judge(int kind, int& otherwise) {
    const Answer& answer = Of(kind);
    const int play = At<int32_t>(match_ + kMatchPlay);
    if (play != kSetPiece) {
      if (kind == kCoached) return kCoached;
      if (!senses_.has_the_ball && !Call<bool>(s_, pes_fn_140A604D0, AddressOf(me_.level), kEverybodyPlaysFirstTime) && !MayPlayFirstTime(answer.act, ComesToHim())) return kNext;
      if (kind == kDribble && senses_.keeps_to_his_dribble && At<int32_t>(at_ + kManDoing) == kDribble) return kind;
      const uint8_t match_kind = At<uint8_t>(match_ + kMatchKind);
      for (const uint8_t practice : kPractices)
        if (match_kind == practice && (answer.act == Act::kPass || answer.act == Act::kClearance)) return kNext;
      if (play == kPlay2 && answer.act != Act::kPass) return kNext;
      if (answer.act == Act::kShot && !IsCloseToGoal() && HasLater(kind, kPassIntoSpace)) return kPassIntoSpace;
      if (answer.act == Act::kClearance) {
        const int pass = InsteadOfClearing(kind, otherwise);
        if (pass != kind) return pass;
      }
      if (IsPass(kind) && IsPointless(kind, answer)) return kNext;
      if (kind == kDribble && PassIsBetter(kind, answer)) return kNext;
      if (Has(kPinpointCrossing) && PrefersACross(kind, answer.act) && HasLater(kind, kCross)) return kCross;
    }
    return IsAllowed(answer, play) ? kind : kNext;
  }

  uint32_t Me() const { return me_.player; }
  const Answer& Of(int kind) const { return thoughts_.answer[kind]; }
  bool HasLater(int kind, int other) const {
    const auto place = [&](int k) { return thoughts_.place[k] >= 0 ? thoughts_.place[k] : int(kNothing); };
    return Of(other).act != Act::kNone && place(kind) < place(other);
  }
  bool Has(int skill) { return Call<bool>(s_, pes_fn_14063E960, teams_, Me(), skill); }
  const Pressed& PressureOnHim() const { return PressureOnTheCarrier(at_ + kManView); }
  const Passes& MatesPasses() const { return At<Passes>(at_ + kManView + kViewPasses); }
  bool IsCloseToGoal() const { return GoalOf(at_ + kManView).IsClose(); }
  int Attack() const { return At<int32_t>(at_ + kManAttack + 0x08); }
  float Course() const { return At<float>(at_ + kManCourse); }
  float Facing() const { return At<float>(motion_ + kMotionFacing); }
  const Answer& Dribble() const { return At<Answer>(at_ + kManDribble); }
  uint64_t Events() const { return At<uint64_t>(teams_ + kTeamsBallEvents); }
  float Bearing(const Vec3& from, const Vec3& to) {
    float bearing;
    Call(s_, pes_fn_140439E50, AddressOf(bearing), AddressOf(from), AddressOf(to));
    return bearing;
  }

  FirstTime ComesToHim() {
    constexpr float kCentimetres = 100;
    return {.above_his_head = float(Call<uint8_t>(s_, pes_fn_14063D8A0, teams_, Me(), kHeight)) / kCentimetres <= senses_.ball.y,
            .has_shot_skill = Has(kOneTouchShoot), .has_pass_skill = Has(kOneTouchPass)};
  }

  bool LastTouchIsAPass() {
    const uint32_t kind = At<uint32_t>(Call<uint64_t>(s_, pes_fn_140A3E190, Events(), 0));
    constexpr uint32_t kLastPass = 3, kEvent16 = 16;
    return (kind >= 1 && kind <= kLastPass) || kind == kEvent16;
  }
  bool LastTouchIsOurs() { return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A3E190, Events(), 0) + 0x04) == me_.side; }

  // The pass he plays instead, the clearance itself, or kNext if he does neither.
  int InsteadOfClearing(int kind, int& otherwise) {
    const auto& n = kPes.clear;
    const Pressed& pressed = PressureOnHim();
    const bool is_alone = pressed.within[0] == 0 || pressed.within[1] < uint32_t(n.dribble_not_against);
    if (is_alone && (senses_.has_the_ball || !LastTouchIsAPass() || LastTouchIsOurs()) && Attack() != 0 && Dribble().act == Act::kDribble &&
        uint32_t(Dribble().receiver) >= uint32_t(n.dribble_instead) && AngleBetween(Dribble().direction, Course()) < n.dribble_on_course)
      return kNext;

    const uint32_t opponent = Call<uint32_t>(s_, pes_fn_140A4EDF0, teams_, me_.side == 0, me_.player, 0);  // the nearest
    if (opponent >= kPlayers) return kNext;
    const bool in_own_box = Call<bool>(s_, pes_fn_140A4C820, teams_, me_.player, me_.side);
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    const Vec3 &he = At<Vec3>(motion_ + kMotionPosition), &expected = At<Vec3>(analysis + kAnalysisBallExpected);
    const float to_ball = Bearing(he, expected);
    const ClearOrPass at = {.room = Room(pressed, to_ball, in_own_box),
                            .open_mate = OpenMate(pressed.opponent[opponent % kTeamSize].direction, in_own_box),
                            .ball_in_the_air = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall))).y >= n.ball_in_the_air &&
                                               expected.y >= n.ball_in_the_air,
                            .came_from_a_mate = LastTouchIsAPass() && LastTouchIsOurs()};
    if (ClearsAHighBall(at)) return kind;
    const bool stays_calm = pes::better_play::Has(pes::better_play::kCalmUnderPressure) && !in_own_box;
    if (IsInTrouble(at) && !stays_calm) {
      const float x = he.x - expected.x, z = he.z - expected.z;
      const uint64_t bearings = analysis + kAnalysisBearings + (me_.player < kPlayers ? me_.player * int64_t(kBearingsOfAMan) : 0) + kBearings;
      const bool opponent_is_there = AngleBetween(At<float>(bearings + 4 * opponent), to_ball) < n.opponent_comes &&
                                     pressed.opponent[opponent % kTeamSize].distance - std::sqrt(z * z + x * x) < n.opponent_as_near;
      if (opponent_is_there || (Call<bool>(s_, pes_fn_140A4C7A0, teams_, AddressOf(he), me_.side) && pressed.within[0] >= uint32_t(n.opponents_in_own_box))) {
        otherwise = kind;
        return kind;
      }
    }
    for (const int pass : {kPassIntoSpace, kPassForward, kLongPass})
      if (HasLater(kind, pass)) return pass;
    return HasLater(kind, kSafePass) && MayPlaySafe() ? kSafePass : kind;
  }

  bool MayPlaySafe() {
    const int receiver = Of(kSafePass).receiver;
    if (senses_.has_the_ball || !Call<bool>(s_, pes_fn_140A638C0, teams_, receiver)) return true;  // only a pass to the keeper is looked at
    const float to_keeper = Call<float>(s_, pes_fn_140439FE0, At<uint64_t>(teams_ + kTeamsAnalysis), me_.player, receiver);
    return AngleBetween(Facing(), to_keeper) <= kPes.clear.keeper_behind_him;
  }

  int OpenMate(float opponents_direction, bool in_own_box) {
    int most = 0;
    for (int mate = 0; mate < kTeamSize; ++mate) {
      for (const PassTo* table : {MatesPasses().to_feet, MatesPasses().into_space}) {
        const PassTo& pass = table[mate];
        most = MostOpen(most, {.openness = pass.openness, .from_his_facing = pass.from_his_facing, .from_the_opponent = AngleBetween(opponents_direction, pass.direction)},
                        in_own_box);
      }
    }
    return most;
  }

  int Room(const Pressed& pressed, float to_ball, bool in_own_box) {
    const Pressure pressure = {.room = pressed.room, .rings = {pressed.rings[0], pressed.rings[1], pressed.rings[2]}};
    int room = kEnoughRoom;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint64_t info = Call<uint64_t>(s_, pes_fn_140A48910, Main(), (me_.side == 0 ? kTeamSize : 0) + nth);
      const int action = At<int8_t>(info + kInfoAction);
      const auto is = [&](void (*question)(PesState&)) { return Call<bool>(s_, question, action); };
      // INF: he lies, falls, staggers or is otherwise out of it
      if (is(pes_fn_140A6E450) || is(pes_fn_140A6E0F0) || Call<bool>(s_, pes_fn_140A6E3C0, info) || is(pes_fn_140A6E4B0)) continue;
      room = RoomWith({.distance = pressed.opponent[nth].distance, .off_the_way = AngleBetween(pressed.opponent[nth].direction, to_ball), .counts_only_near = is(pes_fn_140A6E580)},
                      pressure, room, in_own_box);
    }
    return room;
  }

  // A pass that gives up more than it brings.
  bool IsPointless(int kind, const Answer& pass) {
    if (kind == kSafePass) {
      if (IsCloseToGoal()) return true;
      if (Attack() == kPes.back_pass.through) {
        if (pass.act != Act::kPass || uint32_t(pass.receiver) >= kPlayers) return true;
        const PassTo& way = MatesPasses().to_feet[pass.receiver % kTeamSize];
        return GivesUpThroughBall({.from_attack = way.from_attack, .he_from_course = AngleBetween(Facing(), Course()),
                                   .dribble_from_course = AngleBetween(Dribble().direction, Course()), .can_dribble = Dribble().act != Act::kNone});
      }
    }
    return kind == kPassForward && IsStraightBack(pass.receiver);
  }

  // The last pass that arrived came from the man he would now pass to.
  bool IsStraightBack(int receiver) {
    constexpr int kArrivedPasses = 24, kNoEvent = 55;  // INF
    constexpr uint64_t kPasser = 0x14 + 0x04, kReceiver = 0x14 + 0x64, kFrame = 0x08;
    const uint64_t last = Call<uint64_t>(s_, pes_fn_140A3E940, Events(), kArrivedPasses);
    if (At<int32_t>(last) == kNoEvent) return false;
    const uint32_t ago = At<uint32_t>(match_ + kMatchFrame) - At<uint32_t>(last + kFrame);
    if (ago >= Call<uint32_t>(s_, pes_fn_141E532E0) * kPes.no_return_s) return false;
    const auto is = [&](uint64_t man, uint32_t player) {
      const uint64_t who = Call<uint64_t>(s_, pes_fn_140A62FE0, teams_, player);
      return Call<bool>(s_, pes_fn_140A60300, last + man, AddressOf(who));
    };
    return is(kPasser, receiver) && is(kReceiver, Me());
  }

  // PES never puts the dribble into the list in play (it is what he does if nothing else comes of it), so this waits for a list that has it.
  bool PassIsBetter(int kind, const Answer& dribble) {
    const auto& n = kPes.dribble;
    if (!senses_.has_the_ball && senses_.ball.y > n.ball_in_the_air && !IsWayToGoalFree() &&
        Call<bool>(s_, pes_fn_140A4F720, teams_, AddressOf(senses_.ball), me_.side == 0, n.opponents_within, n.opponents_seen_ahead, 0)) {
      for (const int other : {kPassIntoSpace, kPassForward, kSafePass, kOneTwo, kShoot, kClear, kKeeperClears, kKeeperPassesShort, kKeeperPasses})
        if (HasLater(kind, other)) return true;
    }
    if (At<uint8_t>(at_ + kManView + kViewInDanger) && (HasLater(kind, kSafePass) || HasLater(kind, kLongPass))) return true;
    return AngleBetween(dribble.direction, Course()) > n.turns_back && PressureOnHim().within[1] >= uint32_t(n.turns_back_against) && HasLater(kind, kSafePass);
  }

  bool IsWayToGoalFree() {
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;  // INF
    const float goal_x = FieldAt(0) * (int8_t(int(me_.forward)) == 1 ? 1.0f : -1.0f);
    const float to_goal = Bearing(senses_.ball, {goal_x, 0, 0});
    const float x = senses_.ball.x - goal_x;
    const Vec3 ball = senses_.ball;
    return Call<bool>(s_, pes_fn_14063DE20, teams_, Me(), AddressOf(ball), AddressOf(to_goal), std::sqrt(ball.z * ball.z + x * x), kPes.dribble.lane_angle,
                      kPes.dribble.lane_reach, 0, 0, 0, kNobodyLeftOut);
  }

  // The last word: in play the ball must be nobody's or his side's; at a set piece the kicker does not just dribble.
  bool IsAllowed(const Answer& answer, int play) {
    if (play == kInPlay) {
      const uint32_t owner = Call<uint32_t>(s_, pes_fn_140A627E0, teams_, 0);
      return owner >= kPlayers || SideOf(owner) == me_.side || answer.act == Act::kDribble;
    }
    if (Me() != At<uint32_t>(team_ + kTeamKicker) || IsShotOrClearance(answer.act)) return true;
    if (answer.act != Act::kPass && answer.act != Act::kAct7) return false;
    return !Call<bool>(s_, pes_fn_14063E3A0, teams_, Me(), answer.receiver, At<uint32_t>(AddressOf(answer.direction)), at_ + kManSenses, at_ + kManView);
  }

  PesState& s_;
  uint64_t at_;
  const Himself& me_;
  const Senses& senses_;
  uint64_t teams_, team_, motion_;
  const Thoughts& thoughts_;
  uint64_t match_;
};

// (the man, {.., the teams}) -> what he does, PES's number
void Choose(PesState& s) {
  const uint64_t context = s.gpr[RDX];
  Choice choice(s, s.gpr[RCX], At<uint64_t>(context + 0x08));
  const int kind = choice.Make();
  if (pes::play_log::IsOn()) choice.Note(kind);
  s.gpr[RAX] = uint32_t(kind);
}

}  // namespace

PES_REPLACE_ANSWERS(14210F110, Choose, 4)
