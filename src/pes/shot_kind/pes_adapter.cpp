// Between PES's match and kind.hpp: 0x14211FE20 (the shot's object, what he knows, from, target, the man) answers a kind.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "kind.hpp"

#define PES_FUNCTIONS(X) \
  X(14042D470) X(140439F90) X(14043A0A0) X(14046F230) X(140474C40) X(14063D8A0) X(14063DE20) X(14063E830) X(14063E960) X(140699750) X(1406997A0) X(140699820) X(14069A3E0) X(140A3E190) X(140A48910) X(140A489F0) X(140A48A10) X(140A4E720) X(140A4F160) X(140A57450) X(140A57650) X(140A57800) X(140A62690) X(140A6CBD0) X(140A6E3F0) X(140A8F7C0) X(140A8F820) X(140A8F860) X(140A92D40) X(14124DAD0) X(141E532E0) X(14211FAF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::shot_kind;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x198;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kTarget = 0x68, kAngleOut = 0x78, kOtherOut = 0x80, kFromCopy = 0xA0, kManArgument = 0x28;
constexpr uint64_t kShotFlag3D = 0x3D, kShotAsked = 0x40, kShotBarrable = 0x41;
constexpr uint64_t kViewGoalAt = 2508, kViewFront = 8484, kViewCounts = 0x21D8, kViewOpponents = 0x2128;

class Shooter {
 public:
  explicit Shooter(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - kFrame), shot_(s.gpr[RCX]), t_at_(s.gpr[RDX]), from_(s.gpr[R8]), to_(s.gpr[R9]),
        t_(At<Thought>(t_at_)), man_(At<uint32_t>(entry_ + kManArgument)) {
    s_.gpr[RSP] = frame_;
  }
  ~Shooter() { s_.gpr[RSP] = entry_; }

  bool IsSomebody() const { return man_ <= 21; }
  void LookAround() {
    pieces_ = At<uint64_t>(Main() + 0x360);
    analysis_ = At<uint64_t>(t_.teams + kTeamsAnalysis);
    events_ = At<uint64_t>(t_.teams + kTeamsBallEvents);
    ball_ = At<uint64_t>(Main() + kMainBall);
    field_ = At<uint64_t>(Main() + kMainField);
    pos_ = Motion(man_) + kMotionPosition;
    Ask(pes_fn_140A48910, Main(), man_);  // answer unused
    const uint32_t keeper = Keeper();
    keeper_squared_ = kNumbers.keeper_none;
    if (keeper <= 21) {
      const uint64_t m = Motion(keeper);
      const float x = At<float>(m + kMotionPosition) - At<float>(to_);
      const float z = At<float>(m + kMotionPosition + 8) - At<float>(to_ + 8);
      keeper_squared_ = z * z + x * x;
    }
  }
  float KeeperDistanceSquared() const { return keeper_squared_; }
  float SensedAngle() const { return At<float>(Senses(0x38)); }
  float AngleToTheTarget() {
    const float tz = At<float>(to_ + 8), tx = At<float>(to_), z = At<float>(pos_ + 8), x = At<float>(pos_);
    if (tz == z && tx == x) return 0.f;
    float way = Ask<float>(pes_fn_140A92D40, tx - x, tz - z);
    if (0.f > way) way += 6.28318548f;
    return way * 57.295776f;
  }
  float Turn(float a, float b) { return Ask<float>(pes_fn_14043A0A0, a, b); }
  bool IsTheKeeperBusy() {
    const uint32_t keeper = Keeper();
    if (keeper > 21) return false;
    const uint64_t clip = Ask<uint64_t>(pes_fn_140A48910, Main(), keeper);
    if ((At<uint8_t>(clip + 8) >> 2) & 1) return true;
    return !Ask<bool>(pes_fn_140A6E3F0, uint64_t(int64_t(At<int8_t>(clip + 1))));
  }
  bool IsBarred() { return At<uint8_t>(shot_ + kShotBarrable) && Ask<bool>(pes_fn_140699750, t_.view + kViewGoalAt); }

  void SetFrontFree(bool free) { At<uint8_t>(entry_ + kManArgument) = free; }  // PES keeps it over the man's argument
  int FrontCount() { return At<int32_t>(Front() + 0x10); }
  uint32_t FrontA() { return At<uint32_t>(Front() + 0x30); }
  uint32_t FrontB() { return At<uint32_t>(Front() + 0x34); }
  float WayToTheTarget() { return At<float>(Angle(pos_, frame_ + kAngleOut, to_)); }
  uint32_t Opponents() const { return At<uint8_t>(t_.view + kViewCounts + OtherSide()); }
  uint64_t Opponent(uint32_t k) {
    const uint32_t other = OtherSide();
    uint64_t at = t_.view + kViewOpponents;
    if (other < 2 && k < 11) at += (other * kTeamSize + k) * 8;
    const uint32_t man = At<uint32_t>(at);
    const uint64_t number = man <= 21 ? man % kTeamSize : 0;
    return Ask<uint64_t>(pes_fn_14069A3E0, t_.view + 0x2124, 255) + number * 28;
  }
  float OpponentNear(uint64_t entry) const { return At<float>(entry + 0x4C); }
  float OpponentAngle(uint64_t entry) const { return At<float>(entry + 0x50); }
  bool IsTheBallComing() const { return At<uint8_t>(Senses(0x6C)) != 0; }
  bool HasJustTurned() {
    just_ = At<uint8_t>(Senses(0x6F)) != 0;
    return just_;
  }
  int ShootingSide() {
    const uint64_t action = Ask<uint64_t>(pes_fn_140A489F0, Main(), uint32_t(t_.he->player));
    return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, action) + 0x34);
  }
  int Attribute38() { return Ask<uint8_t>(pes_fn_14063D8A0, t_.teams, man_, kNumbers.attribute_38); }
  bool IsInRange() { return Ask<bool>(pes_fn_140699820, t_.view + kViewGoalAt); }
  bool IsSecondChance() { return Ask<bool>(pes_fn_1406997A0, t_.view + kViewGoalAt); }
  void MarkAsked() { At<uint8_t>(shot_ + kShotAsked) = 1; }
  float ViewB54() const { return At<float>(t_.view + 0xB54); }
  float ViewB40() const { return At<float>(t_.view + 0xB40); }
  float Distance() const { return At<float>(t_.view + 0xB3C); }

  void LookAtTheLastEvent() { event_ = Ask<uint64_t>(pes_fn_140A3E190, events_, 0); }
  int EventKind() const { return At<int32_t>(event_); }
  int EventHow() const { return At<int32_t>(event_ + 0x40); }
  bool HasSkillByNumber(int skill) {  // asked with his own number
    return Ask<bool>(pes_fn_14063E960, t_.teams, uint32_t(t_.he->player), skill);
  }
  bool HasSkill(int skill) { return Ask<bool>(pes_fn_14063E960, t_.teams, man_, skill); }
  bool HasPlaystyle(int which) { return Ask<bool>(pes_fn_14063E830, t_.teams, man_, which); }
  float BallsWayOffTheGoal() {
    const uint64_t speed = Ask<uint64_t>(pes_fn_140A57450, At<uint64_t>(Main() + kMainBall), frame_ + kTarget, 0);
    const float way = At<float>(Ask<uint64_t>(pes_fn_14046F230, speed, frame_ + kAngleOut));
    At<uint64_t>(frame_ + kTarget + 4) = 0;
    float x = At<float>(field_);
    if (uint8_t(int(t_.he->forward)) != 1) x = -x;
    At<float>(frame_ + kTarget) = x;
    const float goal = At<float>(Angle(Senses(0x40), frame_ + kAngleOut, frame_ + kTarget));
    return Turn(way, goal);
  }
  void MeasureTheWayToTheBall() { Angle(pos_, frame_ + kAngleOut, Senses(0x40)); }
  float WayToTheBall() const { return At<float>(frame_ + kAngleOut); }
  float BallSpeed() {
    const float v = Ask<float>(pes_fn_140A57650, ball_, 0);
    return Ask<float>(pes_fn_14042D470, v);
  }
  float EventAngle() {
    Ask(pes_fn_140A6CBD0, event_ + 0x56, frame_ + kTarget);
    return At<float>(Ask<uint64_t>(pes_fn_14046F230, frame_ + kTarget, frame_ + kOtherOut));
  }
  void AskAboutTheCone() {
    const uint64_t way = Angle(pos_, frame_ + kOtherOut, Senses(0x40));
    Ask(pes_fn_140A4F160, t_.teams, OtherSide(), pos_, At<float>(way), kNumbers.opponent_cone, kNumbers.opponent_reach);
  }
  bool IsTheBlockThere() {
    const uint64_t way = Angle(from_, entry_ + kManArgument, to_);
    for (int axis = 0; axis < 3; ++axis) At<uint32_t>(frame_ + kFromCopy + axis * 4) = At<uint32_t>(from_ + axis * 4);
    const uint32_t man = uint32_t(t_.he->player);
    const uint32_t half = Ask<uint32_t>(pes_fn_141E532E0) >> 1;
    return Ask<bool>(pes_fn_14063DE20, t_.teams, man, frame_ + kFromCopy, way, kNumbers.block_a, kNumbers.block_b, kNumbers.block_c, 1,
                     half, 0, uint32_t(-1));
  }
  void DrawTheTarget(float times, float divided_by) {
    for (int axis = 0; axis < 3; ++axis) At<uint32_t>(frame_ + kTarget + axis * 4) = At<uint32_t>(from_ + axis * 4);
    float far = Ask<float>(pes_fn_140A8F860, from_, to_);
    far = far * times / divided_by;
    const uint64_t way = Angle(from_, entry_ + kManArgument, to_);
    Ask(pes_fn_140A8F7C0, frame_ + kTarget, way, far);
  }
  bool Asks14211FAF0() {
    return Ask<bool>(pes_fn_14211FAF0, t_at_, from_, frame_ + kTarget, man_, At<uint8_t>(shot_ + kShotFlag3D), kNumbers.debug_colour);
  }
  bool SeesRoom(float to_target) {
    return Ask<bool>(pes_fn_140A4E720, t_.teams, man_, to_target, kNumbers.look_half, kNumbers.look_far, 0, 0, 0.f);
  }
  bool IsBallDeep() const { return !(At<float>(field_ + 0x18) > t_.he->forward * At<float>(Senses(0x40))); }
  float BallFromHimSquared() {
    const uint64_t he = AddressOf(*t_.he);
    const uint64_t ball = Ask<uint64_t>(pes_fn_140A57800, ball_);
    return Ask<float>(pes_fn_140A8F820, ball, he + 0x18);
  }
  float AnalysisAngle() { return Ask<float>(pes_fn_140439F90, analysis_, uint32_t(int(t_.he->forward)), uint32_t(t_.he->player)); }
  float SensedShare() const { return At<float>(Senses(0x44)); }
  int Power() const { return At<uint8_t>(pieces_ + 4); }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Senses(uint64_t at) const { return AddressOf(*t_.senses) + at; }
  uint32_t OtherSide() const { return man_ >= 11 ? 0 : 1; }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint32_t Keeper() { return Ask<uint32_t>(pes_fn_140A62690, t_.teams, OtherSide()); }
  uint64_t Front() { return Ask<uint64_t>(pes_fn_14069A3E0, t_.view + kViewFront, 255); }
  uint64_t Angle(uint64_t at, uint64_t out, uint64_t to) { return Ask<uint64_t>(pes_fn_140474C40, at, out, to); }

  PesState& s_;
  const uint64_t entry_, frame_, shot_, t_at_, from_, to_;
  const Thought& t_;
  const uint32_t man_;
  uint64_t pieces_ = 0, analysis_ = 0, events_ = 0, ball_ = 0, field_ = 0, pos_ = 0, event_ = 0;
  float keeper_squared_ = 0.f;
  bool just_ = false;
};

void ShotKindReplaced(PesState& s) {
  int kind;
  {
    Shooter he(s);
    kind = ShotKind(he);
  }
  s.gpr[RAX] = uint32_t(kind);
}

}  // namespace

PES_REPLACE_ANSWERS(14211FE20, ShotKindReplaced, 4, {s.gpr[RCX] + kShotAsked, 1}, {s.gpr[4] + 0x28, 8, true})  // PES uses its fifth argument's place up
