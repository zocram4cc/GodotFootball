// Where PES lets the man on the ball think of a shot: reads what shot.hpp asks for out of PES's match. Everything here knows PES's calling convention
// and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-carrier-ai.md 4.1, 5.1.
#include <algorithm>
#include <cmath>

#include "../angles.hpp"
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "shot.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A489F0) X(140A62780) X(140A62690) X(140A714A0) X(140A57800) X(140A4C930) X(140A6E3F0) X(140A6E300) \
  X(140439F50) X(140439F90) X(140A4DCC0) X(140A57450) X(14046F230) X(140474C40) X(14063D8A0) X(14063E960) X(14063E830) X(140A604D0) X(140A8F7C0) \
  X(140439E50) X(14063DE20) X(140A3E190) X(140A57650) X(14042D470) X(140A6CBD0) X(140A4E720) X(14061E7C0) X(140A53DA0) X(140A90FD0) X(141E532D0) \
  X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier_shot;
using namespace pes::carrier;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8 };

struct Plans {
  uint8_t unknown_00[0xA0];
  int32_t chosen;
  uint8_t unknown_A4[0x2C];
  float to_target;
  uint8_t unknown_D4[5], holds_target;
  uint8_t unknown_DA[2];
  uint32_t unknown_DC;  // INF, all but the chosen one
};
static_assert(offsetof(Plans, to_target) == 0xD0 && offsetof(Plans, holds_target) == 0xD9 && offsetof(Plans, unknown_DC) == 0xDC);
constexpr int kMiddleShot = 2, kCurveShot = 3, kShotPassFromGoal = 8;

struct Thought {
  const Himself* he;
  uint64_t teams, unknown_10[2];
  const Senses* senses;
  uint64_t view, unknown_30;
  const Plans* plans;
};
static_assert(offsetof(Thought, senses) == 0x20 && offsetof(Thought, plans) == 0x38);

struct Answer {
  int32_t act, unknown_04, shot;
  float x, z, y;
};
constexpr int kActShot = 1;

// PES's thought of a shot, with what it remembers of it.
struct Memory {
  uint8_t unknown_00[0x3D], unknown_3D;  // INF: how a lane is looked at
  uint8_t unknown_3E[2], could_get_nearer, above_his_head;
};
static_assert(offsetof(Memory, could_get_nearer) == 0x40);

enum Skill { kLongRangeCurler = 7, kKnuckle = 8, kFirstTimeShot = 11, kDroppingShot = 33, kRisingShot = 34 };
constexpr int kLongRanger = 5;
constexpr int kStrongFootSide = 0x34, kWeakFootUse = 0x26, kFinishing = 0x1A, kHeight = 0x31;
constexpr uint64_t kInfoAction = 0x01, kInfoFlags = 0x08, kInfoAbilities = 0x70;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfGoal = 0x08, kFieldGoalHeight = 0x0C, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18;
constexpr uint64_t kTeamForward = 0x254, kTeamHeading = 0x250, kTeamPlaceKinds = 0x4C00;
constexpr int kGoalkeeper = 0;
constexpr uint32_t kLaneOfAShot = 0xFF0000FF, kNobodyLeftOut = 0xFFFFFFFF;  // INF

class Thinking {
 public:
  Thinking(PesState& s, Memory& memory, const Thought& t)
      : s_(s), memory_(memory), he_(*t.he), senses_(*t.senses), teams_(t.teams), view_(t.view), analysis_(At<uint64_t>(t.teams + kTeamsAnalysis)), goal_(GoalOf(t.view)),
        plans_(*t.plans), others_(he_.side == 0), motion_(Call<uint64_t>(s, pes_fn_140A48A10, Main(), he_.player)), info_(Info(he_.player)),
        keeper_(Call<uint32_t>(s, pes_fn_140A62690, t.teams, others_)) {}

  // Fills the answer if he shoots.
  void Decide(Answer& answer) {
    const float height = float(Ability(kHeight)) * n_.head_height / kCentimetres;
    memory_.could_get_nearer = 0, memory_.above_his_head = senses_.ball.y > height;
    if (Never()) return;
    aim_ = BestPlace();
    Shot shot;
    if (Always()) shot = kPlainShot;
    else if (!senses_.has_the_ball && !senses_.meets_the_ball && AngleBetween(Bearing(senses_.ball, aim_), senses_.facing) > n_.never.turned_from_goal) return;
    else if (IsAsPlanned()) shot = kPlainShot;
    else shot = goal_.IsInFront() ? InFront() : plans_.chosen == kCurveShot ? kNoShot : FromTheSide();

    if (LevelAllows(n_.kind.level_curls)) {
      if (const Vec3 curled = CurledPlace(); MayCurl(curled)) shot = kCurledShot, aim_ = curled;
    }
    if (LevelAllows(n_.kind.level_chips)) {
      if (const Vec3 middle = MiddleOfTheGoal(); MayChip(middle)) shot = kChip, aim_ = middle;
    }
    if (shot != kNoShot) answer = {.act = kActShot, .unknown_04 = answer.unknown_04, .shot = shot, .x = aim_.x, .z = aim_.z, .y = aim_.y};
  }

 private:
  static constexpr float kCentimetres = 100;
  static constexpr const Numbers& n_ = kPes;

  // --- What he reads

  uint32_t Me() const { return he_.player; }
  int Way() const { return int(he_.forward); }
  uint64_t Info(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), player); }
  uint8_t Ability(int which) { return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A489F0, Main(), Me()) + kInfoAbilities + which); }
  uint8_t Listed(int which) { return Call<uint8_t>(s_, pes_fn_14063D8A0, teams_, Me(), which); }
  bool Has(Skill skill) { return Call<bool>(s_, pes_fn_14063E960, teams_, Me(), int(skill)); }
  bool HasShootingSkill() { return Has(kDroppingShot) || Has(kRisingShot); }
  bool IsLongRanger() { return Call<bool>(s_, pes_fn_14063E830, teams_, Me(), kLongRanger); }
  bool LevelAllows(int what) { return Call<bool>(s_, pes_fn_140A604D0, AddressOf(he_.level), what); }
  int Percent() const { return At<uint8_t>(At<uint64_t>(Main() + 0x360) + 0x04); }
  const Vec3& Position() const { return At<Vec3>(motion_ + kMotionPosition); }
  uint64_t RealBall() const { return At<uint64_t>(Main() + kMainBall); }
  const Vec3& BallNow() { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57800, RealBall())); }

  float Bearing(const Vec3& from, const Vec3& to) {
    float bearing;
    Call(s_, pes_fn_140474C40, AddressOf(from), AddressOf(bearing), AddressOf(to));
    return bearing;
  }
  float WayOf(const Vec3& movement) {
    float bearing;
    Call(s_, pes_fn_14046F230, AddressOf(movement), AddressOf(bearing));
    return bearing;
  }
  float WayTheBallComes() {
    Vec3 movement;
    return WayOf(At<Vec3>(Call<uint64_t>(s_, pes_fn_140A57450, RealBall(), AddressOf(movement), 0)));
  }
  Vec3 Towards(Vec3 from, float bearing, float distance) {
    Call(s_, pes_fn_140A8F7C0, AddressOf(from), AddressOf(bearing), distance);
    return from;
  }
  static float FlatDistance(const Vec3& a, const Vec3& b) {
    const float x = a.x - b.x, z = a.z - b.z;
    return std::sqrt(z * z + x * x);
  }
  static float SquaredDistance(const Vec3& a, const Vec3& b) {
    const float x = a.x - b.x, z = a.z - b.z;
    return z * z + x * x;
  }
  float BallFromHim() {
    const Vec3& ball = BallNow();
    const float x = ball.x - he_.position.x, y = ball.y - he_.position.y, z = ball.z - he_.position.z;
    return std::sqrt(y * y + x * x + z * z);
  }
  float HalfLengthAhead() const { return int8_t(Way()) == 1 ? FieldAt(kFieldHalfLength) : -FieldAt(kFieldHalfLength); }
  // INF: where he would shoot to from where he stands, by PES's tables
  float ToTheGoal() { return Call<float>(s_, pes_fn_140439F90, analysis_, Way(), Me()); }

  bool HasKeeper() const { return IsPlayer(keeper_); }
  bool KeeperIsReady() {  // INF
    if (!HasKeeper()) return false;
    const uint64_t keeper = Info(keeper_);
    return (At<uint8_t>(keeper + kInfoFlags) >> 2 & 1) || !Call<bool>(s_, pes_fn_140A6E3F0, int(At<int8_t>(keeper + kInfoAction)));
  }
  float KeeperFromAimSquared() {
    constexpr float kNoKeeper = 999;
    return HasKeeper() ? SquaredDistance(At<Vec3>(Call<uint64_t>(s_, pes_fn_140A48A10, Main(), keeper_) + kMotionPosition), aim_) : kNoKeeper;
  }

  // Part of the way from the ball to a place in the goal.
  bool IsLaneFree(const Vec3& place, Part part, uint8_t how) {
    const Vec3 ball = senses_.ball, end = Towards(ball, Bearing(ball, place), FlatDistance(ball, place) * part.times / part.over);
    float bearing;
    Call(s_, pes_fn_140439E50, AddressOf(bearing), AddressOf(ball), AddressOf(end));
    return Call<bool>(s_, pes_fn_14063DE20, teams_, Me(), AddressOf(ball), AddressOf(bearing), FlatDistance(ball, end), n_.lane.angle, n_.lane.width, 0, 0, how, kLaneOfAShot);
  }
  bool IsWayFree(float bearing, float distance, float angle, float width, uint32_t frames_ahead) {
    const Vec3 ball = senses_.ball;
    return Call<bool>(s_, pes_fn_14063DE20, teams_, Me(), AddressOf(ball), AddressOf(bearing), distance, angle, width, 1, frames_ahead, 0, kNobodyLeftOut);
  }

  // Where he looks, a little towards the side of his strong foot if the other is weak.
  bool HasGoodWeakFoot() { return Listed(kWeakFootUse) >= n_.good_weak_foot; }
  float LooksTo() {
    const float facing = Wrapped(senses_.facing);
    if (HasGoodWeakFoot()) return facing;
    return Wrapped(facing + (Ability(kStrongFootSide) == 0 ? n_.weak_foot_side : -n_.weak_foot_side));
  }

  // --- No shot, whatever else

  bool Never() {
    const auto& n = n_.never;
    if (IsTooFarForPractice()) return true;
    if (Call<bool>(s_, pes_fn_140A4C930, teams_, Me(), BallNow().x)) return true;  // INF: the ball is over the goal line
    constexpr int kAction18 = 18;
    if (At<int8_t>(info_ + kInfoAction) == kAction18) return true;
    if (!goal_.IsInSight() && !KeeperIsReady()) return true;
    if (!senses_.has_the_ball && TheBallComesBadly()) return true;
    return plans_.to_target < n.keeps_a_target_nearer_than && plans_.holds_target && plans_.unknown_DC == 0 && !(goal_.distance < n.but_shoots_nearer_than);
  }

  bool IsTooFarForPractice() {
    constexpr uint64_t kMatchKind = 0x1775, kPlaceOf = 0xB2, kSquaredDistances = 0x04;
    const uint8_t kind = At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchKind);
    if (kind != 3 && kind != 9 && kind != 10) return false;
    const uint64_t to_goal = Call<uint64_t>(s_, pes_fn_140A714A0, analysis_, Way());  // the men by their distance to the goal
    if (!IsPlayer(Me())) return false;
    const int place = At<uint8_t>(to_goal + kPlaceOf + Me()) + (Me() >= kTeamSize ? kTeamSize : 0);
    return At<float>(to_goal + 8 * place + kSquaredDistances) > Square(n_.never.practice_farther_than);
  }

  bool TheBallComesBadly() {
    const auto& n = n_.never;
    Vec3 goal;
    Call(s_, pes_fn_140A62780, AddressOf(goal), teams_, others_);
    const float distance = SquaredDistance(senses_.ball, goal);
    if (plans_.chosen != kShotPassFromGoal && !senses_.meets_the_ball) {
      if (AngleBetween(Bearing(senses_.ball, goal), Call<float>(s_, pes_fn_140439F50, analysis_, Me())) > n.ball_comes_from_behind) return true;
      if (distance > Square(n.ball_farther_than)) return true;
    }
    if (!memory_.above_his_head && Call<bool>(s_, pes_fn_140A6E300, int(At<int8_t>(info_ + kInfoAction)))) return true;
    if (distance > Square(n.farther_out) && AngleBetween(ToTheGoal(), Call<float>(s_, pes_fn_140439F50, analysis_, Me())) > n.turned_away_farther_out &&
        Call<float>(s_, pes_fn_140A4DCC0, teams_, others_, Me()) > n.slow_to_turn)
      return true;
    if (!senses_.meets_the_ball) return false;
    const float to_ball = Bearing(Position(), senses_.ball);
    return AngleBetween(WayTheBallComes(), to_ball) < n.ball_across_him && AngleBetween(Bearing(Position(), BallNow()), to_ball) > n.ball_across_him;
  }

  // --- A shot, whatever else

  bool IsHeader() const { return memory_.above_his_head && goal_.IsInSight() && goal_.distance <= goal_.for_a_header; }
  bool Always() {
    const auto& n = n_.always;
    if (goal_.distance < n.nearer_than && goal_.angle < n.within_angle && KeeperIsReady()) return true;
    return goal_.IsAtTheGoal() || IsHeader() || plans_.chosen == kShotPassFromGoal;
  }

  bool IsAsPlanned() {
    const auto& n = n_.planned;
    if (plans_.chosen != kMiddleShot || senses_.shot_is_blocked) return false;
    if (!goal_.IsInFront() && !goal_.IsClose() && PressureOnTheCarrier(view_).within[0] < uint32_t(n.opponents_near)) return false;
    if (goal_.front_far < goal_.distance || !(SquaredDistance(BallNow(), he_.position) > Square(n.ball_from_him))) return false;
    if (!(AngleBetween(ToTheGoal(), LooksTo()) < TurnAllowedAsPlanned(goal_.distance, {goal_.front_near, goal_.front_far}, HasGoodWeakFoot()))) return false;
    constexpr uint64_t kViewOfGoal = 0x898, kEach = 0x1C, kThird = 2 * 8 + 4;  // INF
    const int place = he_.unknown_04 < kTeamSize ? he_.unknown_04 : 0;
    return At<float>(view_ + kViewOfGoal + int64_t(kEach) * place + kThird) > n.view_of_goal;
  }

  // --- A shot if it is good enough

  // Nobody hurries him where he shoots to.
  bool HasTime(const Pressed& pressed, float bearing) {
    const auto& n = n_.hurried;
    constexpr uint64_t kNearest = 0x2128, kCount = 0x21D8, kOfASide = 0x58;
    bool has_time = true;
    for (int nth = 0; nth < kTeamSize && nth < At<uint8_t>(view_ + kCount + others_); ++nth) {
      const uint32_t opponent = At<uint32_t>(view_ + kNearest + others_ * kOfASide + nth * 8);
      const auto& stands = pressed.opponent[IsPlayer(opponent) ? opponent % kTeamSize : 0];
      if (stands.distance > Square(n.opponent_nearer_than)) break;
      if (AngleBetween(bearing, stands.direction) < n.opponent_side) {
        has_time = false;
        break;
      }
    }
    return has_time && (senses_.has_the_ball || !IsCrowded(pressed));
  }
  static bool IsCrowded(const Pressed& pressed) { return pressed.within[0] >= n_.hurried.near_him || pressed.within[1] >= n_.hurried.around_him; }

  Shot InFront() {
    const auto& n = n_.in_front;
    if (IsHeader()) return kNoShot;
    const Pressed& pressed = PressureOnTheCarrier(view_);
    const float to_aim = Bearing(Position(), aim_);
    const bool has_time = pressed.room >= 2 || HasTime(pressed, to_aim);
    const float keeper = KeeperFromAimSquared();
    if (goal_.IsClose()) {
      memory_.could_get_nearer = 1;
      if (AngleBetween(to_aim, LooksTo()) > TurnAllowedClose(n.turned - goal_.angle, goal_.distance, goal_.front_near, n.turned_less_when_far, n.far_from)) return kNoShot;
      if (!senses_.has_the_ball && KeeperIsReady()) return kNoShot;
      if (!TakesItClose(has_time, keeper)) return kNoShot;
      return CloseShotBecomes(senses_.ball.y, goal_.distance, Percent());
    }
    if (goal_.IsInRange()) {
      if (senses_.shot_is_blocked || !IsFreeInRange(has_time, keeper, to_aim)) return kNoShot;
      if (he_.forward * senses_.ball.x < FieldAt(kFieldBoxLine) && !Has(kKnuckle) && !HasShootingSkill() && !IsLongRanger()) return kNoShot;
      if (BallFromHim() < Square(n.ball_near) || AngleBetween(LooksTo(), ToTheGoal()) > n.turned_in_range - goal_.angle) return kNoShot;
      if (!IsLaneFree(aim_, n.lane_in_range, memory_.unknown_3D)) {
        memory_.could_get_nearer = 1;
        return kNoShot;
      }
    } else if (!IsLaneFree(aim_, n.lane_far_out, memory_.unknown_3D) || BallFromHim() < Square(n.ball_far_out) || keeper < Square(n.keeper_far_out)) {
      return kNoShot;
    }
    return PlainShotBecomes({.has_the_ball = senses_.has_the_ball != 0, .has_knuckle = Has(kKnuckle), .has_dropping_or_rising = HasShootingSkill(),
                             .turned = AngleBetween(senses_.facing, to_aim)},
                            Percent());
  }

  bool IsFreeInRange(bool has_time, float keeper, float to_aim) {
    const auto& n = n_.in_front;
    if (!has_time) return Call<bool>(s_, pes_fn_140A4E720, teams_, Me(), to_aim, n.half_turn, n.room_to_swing, 0, 0, 0.0f);
    if (IsLongRanger()) return true;
    return (senses_.has_the_ball || KeeperIsReady() || Has(kFirstTimeShot)) && !(keeper < Square(n.keeper_near));
  }

  // Close to the goal: at once, or does he go nearer first?
  bool TakesItClose(bool has_time, float keeper) {
    const auto& n = n_.in_front;
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    const uint32_t touch = At<uint32_t>(event);
    bool at_once = keeper > Square(n.keeper_far);
    if (!senses_.has_the_ball) {
      if (Has(kFirstTimeShot) && AngleBetween(WayTheBallComes(), Bearing(senses_.ball, {HalfLengthAhead(), 0, 0})) > n.first_time_from_side) at_once = true;
      const Pass pass = PassThatComes(event);
      if (pass == Pass::kTooStraight) return false;
      if (pass == Pass::kGood) at_once = true;
    }
    const bool may_wait = has_time && goal_.distance > n.goes_nearer_from;
    constexpr uint32_t kControl = 7;
    if (!senses_.has_the_ball && may_wait && senses_.shot_is_blocked && touch == kControl) return false;
    if (!at_once && may_wait &&
        IsWayFree(Bearing(senses_.ball, aim_), n.way_looked_at, n.way_angle, n.way_width, Call<uint32_t>(s_, pes_fn_141E532E0) / 2))
      return false;
    return IsLaneFree(aim_, n.lane_close, memory_.unknown_3D);
  }

  // A pass on its way to him, for a shot first time.
  enum class Pass { kNone, kTooStraight, kGood };
  Pass PassThatComes(uint64_t event) {
    const auto& n = n_.in_front;
    constexpr uint32_t kLastPass = 3, kEvent16 = 16;
    constexpr uint64_t kVariant = 0x40, kMovement = 0x56;
    const uint32_t kind = At<uint32_t>(event);
    if ((kind < 1 || kind > kLastPass) && kind != kEvent16) return Pass::kNone;
    if (const int variant = At<int32_t>(event + kVariant); variant == 3 || variant == 4) return Pass::kGood;  // INF: a cross
    const float to_ball = Bearing(Position(), senses_.ball), kmh = Call<float>(s_, pes_fn_14042D470, Call<float>(s_, pes_fn_140A57650, RealBall(), 0));
    Vec3 movement;
    Call(s_, pes_fn_140A6CBD0, event + kMovement, AddressOf(movement));
    const float off = AngleBetween(to_ball, WayOf(movement));
    if (kmh < n.hard_pass_kmh) return Pass::kNone;
    return off < n.straight_pass ? Pass::kTooStraight : off < n.side_pass ? Pass::kGood : Pass::kNone;
  }

  Shot FromTheSide() {
    const auto& n = n_.from_the_side;
    if (IsHeader()) return kNoShot;
    const float to_aim = Bearing(Position(), aim_), turned = AngleBetween(senses_.facing, to_aim);
    if (turned > n.never_turned) return kNoShot;
    const Pressed& pressed = PressureOnTheCarrier(view_);
    bool has_time = true;
    if (pressed.room == 0) has_time = pressed.within[0] == 0 ? senses_.has_the_ball || !IsCrowded(pressed) : HasTime(pressed, Bearing(Position(), senses_.ball));
    if (has_time) {
      if (!senses_.has_the_ball) return kNoShot;
      if (senses_.shot_is_blocked) memory_.could_get_nearer = 1;
    }
    const float may_turn = HasGoodWeakFoot() ? n.turned : n.turned_weak_foot, looks_off = AngleBetween(to_aim, LooksTo()), keeper = KeeperFromAimSquared();
    const auto is_lane_free = [&] { return IsLaneFree(aim_, n.lane, memory_.unknown_3D); };
    if (goal_.IsClose()) {
      if (looks_off > TurnAllowedClose(may_turn, goal_.distance, goal_.front_near, n.turned_less_when_far, n.far_from)) return kNoShot;
      if (has_time && goal_.distance > n.waits_farther_than && keeper < Square(n.keeper_near)) return kNoShot;
      return is_lane_free() ? kPlainShot : kNoShot;
    }
    if (!goal_.IsInRange())
      return is_lane_free() && !(BallFromHim() < Square(n.ball_far_out)) && !(keeper < Square(n.keeper_far_out)) ? kPlainShot : kNoShot;
    if (keeper > Square(goal_.distance) || keeper > Square(n.keeper_within)) return kPlainShot;
    if (senses_.shot_is_blocked || turned > n.turned_in_range || BallFromHim() < Square(n.ball_near) || !is_lane_free()) return kNoShot;
    const bool good_enough = IsGoodEnough({.distance = goal_.distance, .angle = goal_.angle, .turned = turned, .distances = {goal_.side_near, goal_.side_far},
                                           .angles = {goal_.front_angle, goal_.side_angle}, .finishing = float(Ability(kFinishing)), .has_shooting_skill = HasShootingSkill()});
    return good_enough && !(looks_off > may_turn * 0.5f) ? kPlainShot : kNoShot;
  }

  // --- The other shots

  bool MayCurl(const Vec3& place) {
    constexpr uint32_t kSeesThePosts = 0x1800;  // INF
    if (plans_.chosen != kMiddleShot && plans_.chosen != kCurveShot && !Has(kLongRangeCurler)) return false;
    if (!senses_.has_the_ball || !(goal_.distance >= 0) || !(goal_.flags & kSeesThePosts)) return false;
    if (AngleBetween(senses_.facing, Bearing(Position(), place)) > n_.kind.curl_turned) return false;
    // Not when he already looks between the lines of the goal area: he bends it in from beside them.
    const float x = he_.forward * FieldAt(kFieldHalfLength), z = FieldAt(kFieldGoalAreaHalfWidth);
    const float one = Bearing(senses_.ball, {x, 0, z}), other = Bearing(senses_.ball, {x, 0, -z});
    if (senses_.facing >= std::min(one, other) && senses_.facing <= std::max(one, other)) return false;
    if (Listed(kWeakFootUse) == n_.good_weak_foot) return true;
    const float to_place = Bearing(senses_.ball, place) - senses_.facing;
    const float turn = std::abs(to_place) > 180 ? to_place - (to_place < 0 ? -360.0f : 360.0f) : to_place;
    const int strong_side = Listed(kStrongFootSide);
    return (turn < 0 && strong_side == 1) || (turn > 0 && strong_side == 0);
  }

  bool MayChip(const Vec3& middle) {
    const auto& n = n_.kind;
    constexpr uint64_t kMen = 0xB0, kOfASide = 0x58, kSquaredDistance = 0x04;
    const float to_middle = Bearing(senses_.ball, middle);
    if (AngleBetween(to_middle, Bearing(Position(), senses_.ball)) > n.chip_turned || goal_.depth >= n.chip_depth || goal_.distance < n.chip_farther_than) return false;
    const uint64_t to_goal = Call<uint64_t>(s_, pes_fn_140A714A0, analysis_, Way());
    if (At<uint8_t>(to_goal + kMen + others_) && At<float>(to_goal + others_ * kOfASide + kSquaredDistance) < Square(n.chip_opponent)) return false;
    if (!HasKeeper()) return false;
    const uint64_t keeper = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), keeper_);
    if (SquaredDistance(senses_.ball, At<Vec3>(keeper + kMotionPosition)) < Square(n.chip_keeper)) return false;
    const float off_his_line = Call<float>(s_, pes_fn_14061E7C0, analysis_, Way(), keeper_);
    if (off_his_line > Square(n.chip_keeper_off_his_line) && off_his_line > Square(goal_.distance * 0.5f)) return true;
    const Vec3 ball = senses_.ball;
    return Call<bool>(s_, pes_fn_140A53DA0, teams_, keeper_, AddressOf(ball), to_middle, n.chip_turned, goal_.distance / 3, 0.0f);  // INF: he can lift it over him
  }

  // --- Where he aims

  Vec3 MiddleOfTheGoal() {
    constexpr float kAlongThePitch = 90, kAndBack = 270;
    return Towards({}, he_.forward == 1 ? kAlongThePitch : kAndBack, FieldAt(kFieldHalfLength));
  }

  Vec3 CurledPlace() {
    const auto& n = n_.kind;
    Vec3 place = MiddleOfTheGoal();
    const float heading = Wrapped(At<float>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), he_.side) + kTeamHeading));
    const float to_facing = senses_.facing - heading, turn = std::abs(to_facing) > 180 ? to_facing - (to_facing < 0 ? -360.0f : 360.0f) : to_facing;
    place.z = (FieldAt(kFieldHalfGoal) - n.curl_inside_post) * ((turn < 0 ? he_.forward : -he_.forward) >= 0 ? 1.0f : -1.0f);
    place.y = FieldAt(kFieldGoalHeight) * n.curl_height.times / n.curl_height.over;
    return place;
  }

  Vec3 BestPlace() {
    const auto& n = n_.aim;
    const Vec3& ball = senses_.ball;
    const float half_length = FieldAt(kFieldHalfLength), half_goal = FieldAt(kFieldHalfGoal), forward = he_.forward;
    Vec3 place = {HalfLengthAhead(), FieldAt(kFieldGoalHeight) * n.height, 0};
    if (std::abs(ball.z) <= half_goal && half_length - n.over_the_line_from <= forward * ball.x) place.x += forward * n.over_the_line;
    const float error = AimError(he_.level / 100, half_goal);
    Vec3 places[2] = {place, place};
    places[0].z = (half_goal - n.inside_post) * (forward * -n.part_of_goal) - error;
    places[1].z = forward * n.part_of_goal * (half_goal - n.inside_post) - error;
    const float worth[2] = {Worth(places[0]), Worth(places[1])};
    return places[worth[1] > worth[0]];
  }

  float Worth(const Vec3& place) {
    const auto& n = n_.aim;
    const Vec3& ball = senses_.ball;
    const float bearing = Bearing(ball, place);
    const float x = FieldAt(kFieldHalfLength) * he_.forward, post = FieldAt(kFieldHalfGoal) * he_.forward;
    if (Bearing(ball, {x, 0, post}) > bearing || bearing > Bearing(ball, {x, 0, -post})) return 0;  // not between the posts
    constexpr float kRounding = 0.5f;
    const float rate = Call<float>(s_, pes_fn_141E532D0);
    float worth = 1;
    if (!IsWayFree(Wrapped(bearing), FlatDistance(ball, place), n.lane_angle, n.lane_width, uint32_t(int64_t(rate * n.lane_ahead_s + kRounding)))) worth = KeeperLeaves(place);
    if (IsLaneFree(place, n.lane, 0)) worth += n.for_a_free_lane;
    return WorthOfPlace(worth, AngleBetween(senses_.facing, bearing));
  }

  // How far the keeper is off the way of the ball, for the way he has: 1 if he is not in it.
  float KeeperLeaves(const Vec3& place) {
    const auto& n = n_.aim;
    constexpr uint64_t kMotionSpeed = 0x574;
    constexpr float kRounding = 0.5f;
    const Vec3& ball = senses_.ball;
    const uint64_t team = Call<uint64_t>(s_, pes_fn_140A48A30, Main(), others_);
    float worth = 1;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      if (At<int32_t>(team + kTeamPlaceKinds + 4 * nth) != kGoalkeeper) continue;
      const uint64_t motion = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), others_ * kTeamSize + nth);
      const float frames = float(int64_t(Call<float>(s_, pes_fn_141E532D0) * n.keeper_ahead_s + kRounding));
      const Vec3 &at = At<Vec3>(motion + kMotionPosition), &speed = At<Vec3>(motion + kMotionSpeed);
      const Vec3 he = {frames * speed.x + at.x, frames * speed.y + at.y, frames * speed.z + at.z};
      Vec3 nearest;  // the place on the ball's way nearest to him; below 0 in y if there is none
      Call(s_, pes_fn_140A90FD0, AddressOf(nearest), AddressOf(ball), AddressOf(place), AddressOf(he));
      if (nearest.y < 0 || SquaredDistance(he, ball) < Square(n.keeper_farther_than)) continue;
      worth = FlatDistance(he, nearest) / FieldAt(kFieldHalfGoal) / FlatDistance(ball, nearest);
    }
    return worth;
  }

  PesState& s_;
  Memory& memory_;
  const Himself& he_;
  const Senses& senses_;
  uint64_t teams_, view_, analysis_;
  const Goal& goal_;
  const Plans& plans_;
  int others_;
  uint64_t motion_, info_;
  uint32_t keeper_;
  Vec3 aim_;
};

// (PES's thought of a shot, room for the answer, what he knows)
void ThinkOfAShot(PesState& s) {
  Answer& answer = At<Answer>(s.gpr[RDX]);
  Thinking(s, At<Memory>(s.gpr[RCX]), At<Thought>(s.gpr[R8])).Decide(answer);
}

}  // namespace

PES_REPLACE(142121920, ThinkOfAShot, {s.gpr[RCX] + 0x40, 2}, {s.gpr[RDX], sizeof(Answer)})
