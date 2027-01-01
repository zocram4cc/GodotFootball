// His thoughts in PES's memory. Each function stands for the translated one of the same address.
#include <cstddef>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "heading.hpp"
#include "rounds.hpp"
#include "time_left.hpp"
#include "view.hpp"

#define PES_FUNCTIONS(X)                                                                                                     \
  X(142117350) X(14211EF40) X(1421105B0) X(142111610) X(142119D00) X(1408AEF50) X(14211EEC0) X(140A73E90) X(142110AC0)      \
  X(14211F010) X(14211F050) X(142119DF0) X(140A48910) X(14043A020) X(141052E30) X(14069A3E0) X(140A6E300) \
  X(140A48A30) X(140A489F0) X(140A48A10) X(140A3E190) X(14063C670) X(140698340) X(142138220) X(142137F90) X(140698D10)    \
  X(141E532E0) X(140A8F890) X(140699710) X(140A6CF70) X(14063DD20) X(140474C40) X(1404583B0) X(142117C30) X(14069A500)    \
  X(140699960) X(142118CB0) \
  X(140A62180) X(140699820) X(140A8F7C0) X(14063CD80) X(141587AA0) X(14063D2F0) X(1421B7D40) X(140A3E8A0) X(140A3C050)    \
  X(140A6BD60) X(1408C9DF0) X(14063CD90) \
  X(14211C610) X(14211CA80) X(14211CA50) X(140698930) X(14063C910) X(14211C380)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::carrier_rounds;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kDueFlags = 0x14, kOrder = 0x3E20, kNotRun = 0x4160, kNoResult = 0x1435425D8;
constexpr uint64_t kResultKind = 0x1C, kStepOne = 8, kRoundFrame = 3 * 8 + 112, kRoundResult = 0x20;

struct Result {
  uint8_t bytes[0x1C];
};

class Round {
 public:
  Round(PesState& s, uint64_t self, uint64_t thought, uint64_t sp) : s_(s), self_(self), thought_(thought), result_(sp + kRoundResult) {}
  bool Due(int bit) { return CallFromPesFrame<bool>(s_, pes_fn_142117350, self_ + kDueFlags, bit); }
  void MarkAllNotRun() {
    for (int k = 0; k < 25; ++k) At<uint8_t>(self_ + kNotRun + k) = 1;
  }
  int KindAt(int place) { return CallFromPesFrame<int>(s_, pes_fn_14211EF40, self_ + kOrder, place); }
  bool Take(int kind) {
    it_ = CallFromPesFrame<uint64_t>(s_, pes_fn_1421105B0, self_, int64_t(kind));
    return it_ != 0;
  }
  void Prepare(int kind) { CallFromPesFrame(s_, pes_fn_142111610, self_, thought_, int64_t(kind), it_); }
  void MarkRun(int kind) { At<uint8_t>(self_ + kNotRun + int64_t(kind)) = 0; }
  void ThinkItThrough(int kind) {
    CallFromPesFrame(s_, pes_fn_142119D00, result_);
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_1408AEF50, it_) == 0) {
      CallFromPesFrame(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(it_) + kStepOne)).fn, it_);
      return;
    }
    CallFromPesFrame(s_, pes_fn_14211EEC0, it_, thought_);
    if (At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E90, it_) + kResultKind) == -1) return;
    if (!CallFromPesFrame<bool>(s_, pes_fn_142110AC0, self_, int64_t(kind), it_)) return;
    const auto found = CallFromPesFrame<uint64_t>(s_, pes_fn_140A73E90, it_);
    At<Result>(result_) = At<Result>(found);
    CallFromPesFrame(s_, pes_fn_14211F010, it_);
  }
  void KeepTheResult(int kind) { CallFromPesFrame(s_, pes_fn_14211F050, self_ + kOrder, int64_t(kind), result_); }
  bool NotRun(int kind) const { return At<uint8_t>(self_ + kNotRun + kind) != 0; }
  void KeepNothing(int kind) { CallFromPesFrame(s_, pes_fn_14211F050, self_ + kOrder, kind, kNoResult); }

 private:
  PesState& s_;
  uint64_t self_, thought_, result_, it_ = 0;
};

// (PES's object of the thoughts, what he knows)
void ThinkTheRound(PesState& s) {
  const uint64_t self = s.gpr[RCX], thought = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kRoundFrame;
  Round he(s, self, thought, entry - kRoundFrame);
  GoThroughHisThoughts(he, Numbers{});
  s.gpr[RSP] = entry;
}

constexpr uint64_t kHurryFrame = 8 + 32;
constexpr uint64_t kPlanAim = 0xC0, kPlanTurn = 0xD0, kPlanTurnFromFacing = 0xD4, kPlanHurry = 0xD8;
constexpr uint64_t kHimselfDirection = 0x10, kHimselfAbility = 0x24, kSensesFlag = 0x6C, kViewHurry = 0x31C1, kViewWho = 0x2124;

class Hurrier {
 public:
  Hurrier(PesState& s, uint64_t entry)
      : s_(s), plans_(s.gpr[RCX]), himself_(s.gpr[R8]), senses_(s.gpr[R9]), view_(At<uint64_t>(entry + 0x28)),
        attack_(At<uint64_t>(entry + 0x30)), carry_(At<uint64_t>(entry + 0x40)) {}
  void Begin() { info_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), At<uint32_t>(himself_)); }
  void ClearTurns() { At<uint64_t>(plans_ + kPlanTurn) = 0; }
  bool CarryHasADirection() { return CallFromPesFrame<bool>(s_, pes_fn_142119DF0, carry_); }
  int CarryKind() const { return At<int32_t>(carry_); }
  void SetTurns() {
    At<float>(plans_ + kPlanTurn) = CallFromPesFrame<float>(s_, pes_fn_14043A020, At<float>(carry_ + 0xC), plans_ + kPlanAim);
    At<float>(plans_ + kPlanTurnFromFacing) =
        CallFromPesFrame<float>(s_, pes_fn_14043A020, At<float>(carry_ + 0xC), himself_ + kHimselfDirection);
  }
  float Turn() const { return At<float>(plans_ + kPlanTurn); }
  uint8_t ViewSaysHurry() const { return At<uint8_t>(view_ + kViewHurry); }
  void SetHurry(uint8_t yes) { At<uint8_t>(plans_ + kPlanHurry) = yes; }
  int Level() { return CallFromPesFrame<int>(s_, pes_fn_141052E30, attack_); }
  uint32_t ViewValue(uint64_t at) {
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, view_ + kViewWho, 255) + at);
  }
  bool SenseFlag() const { return At<uint8_t>(senses_ + kSensesFlag) != 0; }
  bool InfoSaysStrict() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int(At<int8_t>(info_ + 1))); }
  float HisAbility() const { return At<float>(himself_ + kHimselfAbility); }

 private:
  PesState& s_;
  uint64_t plans_, himself_, senses_, view_, attack_, carry_, info_ = 0;
};

// (his plans, the teams, himself, his senses, his view, the attack, the team's plan, what he would carry)
void SetWhetherHeMayWait(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Hurrier he(s, entry);
  s.gpr[RSP] = entry - kHurryFrame;
  he.Begin();
  MayHeNotWait(he, Numbers{});
  s.gpr[RSP] = entry;
}

constexpr uint64_t kViewFrame = 7 * 8 + 160, kViewBase = 7 * 8 + 0x17;
constexpr uint64_t kViewSurroundings = 0x10C, kViewPlayers = 0x2B0, kViewNear = 0x898, kViewAround = 0x9CC, kViewPasses = 0xB6C;
constexpr uint64_t kShotReach = 0xB54, kGoalOpen = 0x31C0, kManPlace = 0x55C, kManVelocity = 0x574, kManFacing = 0x554;
constexpr uint64_t kSensesPosition = 0x40, kHimselfAttack = 0x14, kTeamsDone = 0xE0;

class Looker {
 public:
  Looker(PesState& s, uint64_t entry)
      : s_(s), view_(s.gpr[RCX]), teams_(s.gpr[RDX]), himself_(s.gpr[R8]), senses_(s.gpr[R9]), bp_(entry - kViewBase) {}
  void Begin() {
    ball_ = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    field_ = At<uint64_t>(carrier::Main() + carrier::kMainField);
    CallFromPesFrame(s_, pes_fn_140A48A30, carrier::Main(), Team());  // three of these answers are not used
    CallFromPesFrame(s_, pes_fn_140A489F0, carrier::Main(), Number());
    man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), Number());
    CallFromPesFrame(s_, pes_fn_140A48910, carrier::Main(), Number());
    CallFromPesFrame(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsDone), 0);
  }
  void LookAtTheOpponents() {
    const int other = Team() <= 1 ? int(Team() == 0) : 0;
    CallFromPesFrame(s_, pes_fn_14063C670, view_, other, man_ + kManPlace, teams_);
  }
  void LookAtTheMen() {
    CallFromPesFrame(s_, pes_fn_140698340, view_ + kViewSurroundings, teams_, himself_, 0);
    CallFromPesFrame(s_, pes_fn_142138220, view_ + kViewPlayers, teams_, Team());
    CallFromPesFrame(s_, pes_fn_142137F90, view_ + kViewNear, teams_, Team(), view_ + kViewPlayers);
    CallFromPesFrame(s_, pes_fn_140698D10, view_ + kViewAround, teams_, himself_, senses_ + kSensesPosition, view_ + kViewSurroundings, 0);
  }
  void SetGoalOpen(uint8_t yes) { At<uint8_t>(view_ + kGoalOpen) = yes; }
  float SquaredFromWhereHeWillBeToTheGoal(uint32_t divisor) {
    PutTheGoal();
    const float ticks = float(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) / divisor);
    const carrier::Vec3 at = At<carrier::Vec3>(man_ + kManPlace), by = At<carrier::Vec3>(man_ + kManVelocity);
    At<carrier::Vec3>(bp_ - 0x29) = {ticks * by.x + at.x, ticks * by.y + at.y, ticks * by.z + at.z};
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, bp_ - 0x29, bp_ - 0x39);
  }
  bool AroundHimAllows() { return CallFromPesFrame<bool>(s_, pes_fn_140699710, view_ + kViewAround); }
  bool LaneToGoalIsFree(const Numbers& n) {
    PutTheGoal();
    At<carrier::Vec3>(bp_ - 0x29) = At<carrier::Vec3>(bp_ - 0x39);
    const uint32_t ahead = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) / n.ahead_divisor;
    At<carrier::Vec3>(bp_ - 0x19) = At<carrier::Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, ahead));
    const uint32_t half = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) >> 1;
    return CallFromPesFrame<bool>(s_, pes_fn_14063DD20, teams_, Number(), bp_ - 0x19, bp_ - 0x29, n.lane_width, n.lane_margin, 0, half,
                                  0, uint32_t(-1));
  }
  float ShotReach() const { return At<float>(view_ + kShotReach); }
  float FacingOffTheGoal() {  // PES writes the angle where its due flags came in
    float angle = 0.f;
    const auto to = CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, man_ + kManPlace, AddressOf(angle), bp_ - 0x39);
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, man_ + kManFacing, to);
  }
  bool SenseFlag(uint64_t at) const { return At<uint8_t>(senses_ + at) != 0; }
  void LookAtThePasses(uint32_t due) {
    CallFromPesFrame(s_, pes_fn_142117C30, view_ + kViewPasses, teams_, himself_, senses_, due, 255);
  }
  bool RecordIsEmpty() const { return At<uint32_t>(view_ + kViewWho) == 255; }
  void UpdateTheRecord() {
    CallFromPesFrame(s_, pes_fn_14069A500, view_ + kViewWho, teams_, himself_, senses_);
    At<uint8_t>(view_ + kViewHurry) = uint8_t(CallFromPesFrame<int>(s_, pes_fn_140699960, view_ + kViewWho, teams_, himself_, senses_));
  }
  float HalfLength() const { return At<float>(field_); }
  float AttackwardPosition() const { return At<float>(himself_ + kHimselfAttack) * At<float>(senses_ + kSensesPosition); }
  uint32_t RecordValue() {
    return At<uint32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, view_ + kViewWho, 255) + 0x30);
  }
  bool HasAPass(int option) { return CallFromPesFrame<uint32_t>(s_, pes_fn_142118CB0, view_ + kViewPasses, option, 1) != 0; }
  void SetHurry() { At<uint8_t>(view_ + kViewHurry) = 1; }

 private:
  static uint64_t AddressOf(const float& v) { return carrier::AddressOf(v); }
  uint32_t Number() const { return At<uint32_t>(himself_); }
  uint32_t Team() const { return At<uint32_t>(himself_ + 8); }
  // the middle of the goal he plays toward
  void PutTheGoal() {
    const bool plus = uint8_t(int32_t(At<float>(himself_ + kHimselfAttack))) == 1;
    const float length = At<float>(field_);
    At<carrier::Vec3>(bp_ - 0x39) = {plus ? length : -length, 0.f, 0.f};
  }

  PesState& s_;
  uint64_t view_, teams_, himself_, senses_, bp_;
  uint64_t ball_ = 0, field_ = 0, man_ = 0;
};

// (his view, the teams, himself, his senses, the team's plan, the due flags)
void BuildHisView(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t due = At<uint32_t>(entry + 0x30);
  Looker he(s, entry);
  s.gpr[RSP] = entry - kViewFrame;
  he.Begin();
  LookAround(he, Numbers{}, due);
  s.gpr[RSP] = entry;
}

constexpr uint64_t kTimeFrame = 8 * 8 + 400 - 8, kTimeBase = 7 * 8 + 0x90;
constexpr uint64_t kLevelOfTime = 8, kSideValue = 0x134, kMatchPeriod = 0x1168, kTeamBlock = 366160, kFieldLine = 0x18;

class Presser {
 public:
  Presser(PesState& s, uint64_t entry)
      : s_(s), out_(s.gpr[RCX]), teams_(s.gpr[RDX]), himself_(s.gpr[R8]), senses_(s.gpr[R9]), view_(At<uint64_t>(entry + 0x28)),
        plan_(At<uint64_t>(entry + 0x30)), bp_(entry - kTimeBase) {}
  void Begin() {
    match_ = At<uint64_t>(carrier::Main() + carrier::kMainMatch);
    field_ = At<uint64_t>(carrier::Main() + carrier::kMainField);
    done_ = At<uint64_t>(teams_ + kTeamsDone);
    man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(himself_));
    side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), Team());
    side_value_ = At<int32_t>(side_ + kSideValue);
    kind_ = CallFromPesFrame<int>(s_, pes_fn_140A62180, teams_, Team(), 0);
  }
  int Before() const { return At<int32_t>(out_ + kLevelOfTime); }
  bool AroundHimLetsHimTurn() { return CallFromPesFrame<bool>(s_, pes_fn_140699820, view_ + kViewAround); }
  float Facing() const { return At<float>(himself_ + 0x10); }
  float OtherDirection() const { return At<float>(himself_ + 0x30); }
  float AttackwardPosition() const { return At<float>(himself_ + kHimselfAttack) * At<float>(senses_ + kSensesPosition); }
  float FieldLine() const { return At<float>(field_ + kFieldLine); }
  float ViewValue(uint64_t at) const { return At<float>(view_ + at); }
  int TeamPlanValue() const { return At<int32_t>(plan_ + 4); }
  bool NobodyNeededToBeFirstAhead(const Numbers& n) {  // the search finds nobody on the way
    At<carrier::Vec3>(bp_ - 0x28) = At<carrier::Vec3>(man_ + kManPlace);
    KeepTheAttackDirection();
    CallFromPesFrame(s_, pes_fn_140A8F7C0, bp_ - 0x28, bp_ - 0x80, n.ahead);
    EmptyTheList(bp_ - 0x80);
    KeepTheAttackDirection();
    At<carrier::Vec3>(bp_ - 0x10) = At<carrier::Vec3>(man_ + kManPlace);
    CallFromPesFrame(s_, pes_fn_14063D2F0, bp_, teams_, At<uint32_t>(himself_), OtherTeam(), bp_ - 0x10, bp_ - 0x80,
                     At<float>(field_) * n.lane_share_of_field, n.lane_angle, n.first_there_extra, 0, 0, 0, uint32_t(-1));
    return Count() == 0;
  }
  uint32_t Minutes() {
    const auto clubs = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E8A0, done_);
    clubs_ = clubs;
    const float seconds = CallFromPesFrame<float>(s_, pes_fn_140A3C050, match_ + kMatchPeriod);
    return CallFromPesFrame<uint32_t>(s_, pes_fn_140A6BD60, seconds);
  }
  bool HisTeamHasLess(int value) {
    const uint8_t mine = uint8_t(CallFromPesFrame<uint32_t>(s_, pes_fn_1408C9DF0,
                                                            clubs_ + int64_t(int32_t(Team())) * int64_t(kTeamBlock), value));
    const int other = Team() <= 1 ? int(Team() == 0) : 0;
    const uint8_t theirs =
        uint8_t(CallFromPesFrame<uint32_t>(s_, pes_fn_1408C9DF0, clubs_ + int64_t(other) * int64_t(kTeamBlock), value));
    return mine < theirs;
  }
  int Period() const { return At<int32_t>(match_ + kMatchPeriod); }
  uint32_t MenInTheSectorAhead(const Numbers& n) {
    float facing = Facing();
    if (0.f > facing) facing = facing + n.full_circle;
    else if (!(facing < n.full_circle)) facing = facing + -n.full_circle;
    At<carrier::Vec3>(bp_ - 0x70) = At<carrier::Vec3>(man_ + kManPlace);
    At<float>(bp_ - 0x64) = facing;
    At<float>(bp_ - 0x60) = n.sector_length;
    At<float>(bp_ - 0x5C) = n.sector_angle;
    At<float>(bp_ - 0x58) = n.sector_extra;
    EmptyTheList(bp_ - 0x48);
    const int other = OtherTeam();
    const uint32_t number = At<uint32_t>(himself_);
    const uint32_t ticks = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) / 3;
    CallFromPesFrame(s_, pes_fn_14063CD90, bp_, teams_, number, other, bp_ - 0x70, 0, ticks, 0, uint32_t(-1));
    return Count();
  }
  int SideValue() const { return side_value_; }
  int KindOfTeams() const { return kind_; }
  bool JustGotIt() {
    const uint32_t since = At<uint32_t>(senses_ + 0x10);
    return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) * 2 > since;
  }
  void Write(int level) { At<int32_t>(out_ + kLevelOfTime) = level; }

 private:
  uint32_t Team() const { return At<uint32_t>(himself_ + 8); }
  int OtherTeam() const { return Team() <= 1 ? int(Team() == 0) : 0; }
  void KeepTheAttackDirection() {
    const Numbers n;
    float a = At<float>(side_ + 0x250);
    if (0.f > a) a = a + n.full_circle;
    else if (!(a < n.full_circle)) a = a + -n.full_circle;
    At<float>(bp_ - 0x80) = a;
  }
  // PES's list of men at bp: the man at +0, the count at +4, eleven entries from +8; `scratch` holds the empty entry it copies
  void EmptyTheList(uint64_t scratch) {
    At<uint32_t>(bp_ + 4) = 0;
    for (int k = 0; k < 11; ++k) CallFromPesFrame(s_, pes_fn_14063CD80, bp_ + 8 + 8 * k);
    for (int k = 0; k < 11; ++k)
      At<uint64_t>(bp_ + 8 + 8 * k) = At<uint64_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14063CD80, scratch));
    At<uint32_t>(bp_) = 255;
    CallFromPesFrame(s_, pes_fn_141587AA0, bp_ + 4);
  }
  uint32_t Count() { return CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, bp_ + 4); }

  PesState& s_;
  uint64_t out_, teams_, himself_, senses_, view_, plan_, bp_;
  uint64_t match_ = 0, field_ = 0, done_ = 0, man_ = 0, side_ = 0, clubs_ = 0;
  int side_value_ = 0, kind_ = 0;
};

// (the attack, the teams, himself, his senses, his view, the team's plan)
void SetHowPressedHeIs(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Presser he(s, entry);
  s.gpr[RSP] = entry - kTimeFrame;
  he.Begin();
  he.Write(HowPressedIsHe(he, Numbers{}));
  s.gpr[RSP] = entry;
}

constexpr uint64_t kHeadFrame = 3 * 8 + 272;
constexpr uint64_t kPlanSub = 0x58, kPlanSubKind = 0xA0, kPlanTarget = 0xB4, kPlanKind = 0xC4, kAreaOwn = 0x278, kAreaOther = 0x294;

class Header {
 public:
  Header(PesState& s, uint64_t plans, uint64_t thought) : s_(s), plans_(plans), thought_(thought) {
    field_ = At<uint64_t>(carrier::Main() + carrier::kMainField);
  }
  void LookUpHimAndHisSide() {  // neither answer is used
    CallFromPesFrame(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(He_()));
    CallFromPesFrame(s_, pes_fn_140A48A30, carrier::Main(), At<uint32_t>(He_() + 8));
  }
  Vec3 Position() const { return At<Vec3>(He_() + 0x18); }
  float Forward() const { return At<float>(He_() + kHimselfAttack); }
  Vec3 PlaceMadeForThePlan(const Vec3& spot) {
    Vec3 out{};
    CallFromPesFrame(s_, pes_fn_14211C610, carrier::AddressOf(out), thought_, carrier::AddressOf(spot), 0);
    return out;
  }
  int Plan() const { return At<int32_t>(plans_ + kPlanKind); }
  int PlanSubKind() const { return At<int32_t>(plans_ + kPlanSubKind); }
  bool PlanFlag() const { return At<uint8_t>(plans_ + kPlanSub) != 0; }
  float HalfLength() const { return At<float>(field_); }
  float HalfWidth() const { return At<float>(field_ + 4); }
  float AreaLength() const { return At<float>(field_ + 0x10); }
  float AreaWidth() const { return At<float>(field_ + 0x14); }
  Vec3 MiddleOfTheArea(bool first) {  // which areas of the view: OPEN
    const auto area = CallFromPesFrame<uint64_t>(s_, pes_fn_140698930, At<uint64_t>(thought_ + 0x18) + (first ? kAreaOwn : kAreaOther));
    Vec3 middle{};
    CallFromPesFrame(s_, pes_fn_14063C910, area, carrier::AddressOf(middle));
    return middle;
  }
  float SideOfHisGoal() { return CallFromPesFrame<float>(s_, pes_fn_14211CA50, He_()); }
  bool PlaceOfThePlansMan(Vec3& place) {
    const auto who = CallFromPesFrame<uint64_t>(s_, pes_fn_14211CA80, plans_, At<uint32_t>(plans_ + kPlanSubKind));
    if (who == 0) return false;
    const auto number = CallFromPesFrame<uint32_t>(s_, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(who) + 0x38)).fn, who);
    if (number > 21) return false;
    place = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), number) + kManPlace);
    return true;
  }
  float Direction(const Aim& aim) {
    float angle = 0.f;
    CallFromPesFrame(s_, pes_fn_14211C380, carrier::AddressOf(angle), He_(), At<uint64_t>(thought_), He_() + 0x18,
                     carrier::AddressOf(aim.second), carrier::AddressOf(aim.first), carrier::AddressOf(aim.target), aim.share, 0);
    return angle;
  }
  float AngleTo(const Vec3& to) {
    float angle = 0.f;
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, He_() + 0x18, carrier::AddressOf(angle), carrier::AddressOf(to)));
  }
  void SetDirection(float angle) { At<float>(plans_ + kPlanAim) = angle; }
  void SetTarget(const Vec3& to) { At<Vec3>(plans_ + kPlanTarget) = to; }

 private:
  uint64_t He_() const { return At<uint64_t>(thought_ + 8); }

  PesState& s_;
  uint64_t plans_, thought_, field_ = 0;
};

// (his plans, what he knows for them)
void SetWhereThePlanHeads(PesState& s) {
  const uint64_t plans = s.gpr[RCX], thought = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kHeadFrame;
  Header he(s, plans, thought);
  HeadForThePlan(he, Numbers{});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14211E650, SetWhereThePlanHeads, {s.gpr[RCX] + kPlanTarget, 16})
PES_REPLACE(1421197B0, SetHowPressedHeIs, {s.gpr[RCX] + kLevelOfTime, 4})
PES_REPLACE(142119390, BuildHisView, {s.gpr[RCX] + kGoalOpen, 2})
PES_REPLACE(142110370, ThinkTheRound, {s.gpr[RCX] + kNotRun, 25})
PES_REPLACE(14211D9C0, SetWhetherHeMayWait, {s.gpr[RCX] + kPlanTurn, 9})
