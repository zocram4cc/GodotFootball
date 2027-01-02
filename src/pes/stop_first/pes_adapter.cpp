// Between PES's match and rules.hpp. Each rule is (the match's AI, the man, ...) -> whether, and writes nothing but its own stack.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../touch_memory.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A627E0) X(140439EF0) X(14043A0A0) X(1404C8EA0) X(1405A7D10) X(14068BD90) X(140A48A30) X(140A76240) X(140A4D2C0) X(140596C30) X(1404587B0) X(1405A4830)  \
  X(140A4C9A0) X(140A6C6D0) X(141E532D0) X(140A401C0) X(140A6CBD0) X(141E532E0) X(140692810) X(14068F600) X(140A4C720) X(140A92D40)  \
  X(140A4E720) X(140A71500) X(140A53DA0) X(140692A00) X(140692580) X(140458740) X(1404C8DC0) X(14068A730) X(140A4E250) X(14068A8C0) X(1405969B0) X(1404C8E60) X(140456EA0) X(140439FE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::stop_first::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPlaceAt = 0x60, kVectorAt = 0x80, kPointAt = 0xA0, kSideAt = 0xC0;  // in the scratch
constexpr uint64_t kCoachsWords = 0xB748, kCoachsZone = 0xB824, kStaysInside = 0xB6F6;  // of a team
constexpr uint64_t kRunRecords = 0xA2CC, kRunRecordBytes = 52;  // of a team, by a man's number
constexpr uint64_t kTouchPoint = 0x50;                          // of a ball event
constexpr uint64_t kOrderKinds = 0x28C, kOrderStride = 0x40;    // of a team, by a man's number
constexpr uint64_t kFieldGoalAreaLine = 0x10, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18;
constexpr float kSlowest_m_s = pes::stop_first::kNumbers.walking_kmh_in_m_s;
constexpr uint64_t kKickHeading = 0x11C;  // of what a man's body does
constexpr uint64_t kAskedMotion = 0x14, kAskedTarget = 0x1C, kPassTarget = 0x1490, kAfterPass = 0x1494;  // of his info

class Memory : public pes::stop_first::Match {
 public:
  Memory(PesState& s, uint64_t teams, uint32_t man) : s_(s), teams_(teams), man_(man), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  uint32_t Man() const override { return man_; }
  uint32_t ManOnTheBall() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t PassedTo() override { return At<uint32_t>(analysis_ + pes::touch::kAnalysisPassedTo); }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  Vec3 Position(uint32_t player) override { return MotionOf(player).at; }
  float Facing(uint32_t player) override { return MotionOf(player).facing; }
  float BearingFromBall(uint32_t to) override {
    return Ask<float>(pes_fn_140439EF0, analysis_ + pes::touch::kAnalysisBall, AddressOf(MotionOf(to).at));
  }
  float Turn(float from, float to) override { return Ask<float>(pes_fn_14043A0A0, from, to); }
  float BearingBetween(uint32_t from, uint32_t to) override {
    return At<float>(analysis_ + pes::touch::kAnalysisBearings + (uint64_t(from) * pes::touch::kPlayers + to) * 4);
  }
  float DistanceSquared(uint32_t a, uint32_t b) override { return Ask<float>(pes_fn_1404C8EA0, analysis_, a, b); }
  uint32_t Nearest(int side, int at) override {
    return At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisNearest).men[side][at].number;
  }
  int Action(uint32_t player) override { return pes::touch::DoingOf(s_, player).action; }
  float KickHeading(uint32_t player) override { return At<float>(AddressOf(pes::touch::DoingOf(s_, player)) + kKickHeading); }
  Passing PassOf(uint32_t player, pes::stop_first::Match::Asked* asked) override {
    const uint64_t info = pes::touch::InfoOf(s_, player);
    *asked = {At<int32_t>(info + kAskedMotion), At<uint32_t>(info + kAskedTarget)};
    return {At<uint32_t>(info + kPassTarget), At<int32_t>(info + kAfterPass)};
  }

  int CoachsWord(int number) override { return At<int32_t>(Team() + kCoachsWords + uint64_t(int64_t(number)) * 4); }
  int CoachsZone() override { return At<int32_t>(Team() + kCoachsZone); }
  int ZoneOfHisPlace() override { return Zone(AddressOf(MotionOf(man_).at)); }
  int ZoneOfHisAim() override { return Zone(Ask<uint64_t>(pes_fn_140A76240, AddressOf(MotionOf(man_)))); }
  Vec3 PlannedPlace(uint32_t player) override {
    Ask<void>(pes_fn_140596C30, Slot(kPlaceAt), teams_, player);
    return At<Vec3>(Slot(kPlaceAt));
  }
  bool StaysInsideTheBall() override { return At<uint8_t>(Team() + kStaysInside) != 0; }
  int IndexInSide() override { return Ask<int32_t>(pes_fn_1404587B0, man_); }
  bool CanTakePart(uint32_t player) override { return Ask<bool>(pes_fn_1405A4830, teams_, player, uint8_t{0}, uint8_t{1}); }
  bool IsBeyond(float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man_, margin); }
  float Course(uint32_t player) override {
    const pes::touch::Motion& motion = MotionOf(player);
    return Ask<float>(pes_fn_140458740, AddressOf(motion), kSlowest_m_s / FramesPerSecond());
  }
  Vec3 Velocity(uint32_t player) override {
    const pes::touch::Motion& motion = MotionOf(player);
    const float per_tick = kSlowest_m_s / FramesPerSecond();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, AddressOf(motion), Slot(kVectorAt), per_tick));
  }
  float PerTick(float kmh) override { return Ask<float>(pes_fn_1404C8DC0, kmh); }
  float FramesPerSecond() override { return Ask<float>(pes_fn_141E532D0); }

  int LastTouchKind() override { return LastTouch().kind; }
  int TicksSinceLastTouch() override {
    const int ago = At<int32_t>(pes::touch::Match() + pes::touch::kMatchTick) - int32_t(LastTouch().tick);
    return int(std::fabs(float(ago)));
  }
  int TicksHisRunHasLasted() override {
    const uint64_t number = man_ < pes::stop_first::kPlayers ? man_ % pes::stop_first::kTeamSize : 0;
    const uint64_t record = Ask<uint64_t>(pes_fn_140A401C0, Team() + kRunRecords + number * kRunRecordBytes, 0);
    return At<int32_t>(record + 8) - At<int32_t>(record + 4);
  }
  Vec3 LastTouchGoesTo() override {
    Ask<void>(pes_fn_140A6CBD0, AddressOf(LastTouch()) + kTouchPoint, Slot(kPointAt));
    return At<Vec3>(Slot(kPointAt));
  }
  int WholeFramesPerSecond() override { return Ask<int32_t>(pes_fn_141E532E0); }
  float Forward() override { return At<int8_t>(Team() + pes::touch::kTeamForward); }

  float GoalAreaLine() override { return At<float>(At<uint64_t>(Main() + pes::touch::kMainField) + kFieldGoalAreaLine); }
  int OrderKind() override {
    const uint64_t number = man_ < pes::stop_first::kPlayers ? man_ % pes::stop_first::kTeamSize : 0;
    return At<int32_t>(Team() + kOrderKinds + number * kOrderStride);
  }
  bool IsPast(float of, float than, float margin) override {
    return Ask<bool>(pes_fn_140A4C720, of, than, uint8_t(At<uint8_t>(Team() + pes::touch::kTeamForward)), margin);
  }
  float Heading() override { return At<float>(Team() + pes::touch::kTeamHeading); }
  float Atan2(float along_x, float along_z) override { return Ask<float>(pes_fn_140A92D40, along_x, along_z); }
  bool OpponentInTheCone(uint32_t of, float bearing, float cone_deg, float reach_m, bool flag) override {
    return Ask<bool>(pes_fn_140A4E720, teams_, of, bearing, cone_deg, reach_m, uint8_t{0}, uint8_t(flag), 0.0f);
  }
  float BearingToBall(uint32_t from) override {
    return Ask<float>(pes_fn_140439EF0, AddressOf(MotionOf(from).at), analysis_ + pes::touch::kAnalysisBall);
  }
  uint32_t OpponentByDepth(int at) override {
    const int other = OtherSide();
    const uint8_t forward = At<uint8_t>(pes::touch::TeamOf(s_, other) + pes::touch::kTeamForward);
    return At<pes::touch::Ranking>(Ask<uint64_t>(pes_fn_140A71500, analysis_, forward)).men[other][at].number;
  }
  bool OpponentInTheFan(uint32_t opponent, float bearing, float cone_deg, float reach_m) override {
    return Ask<bool>(pes_fn_140A53DA0, teams_, opponent, AddressOf(MotionOf(man_).at), bearing, cone_deg, reach_m, 0.0f);
  }

  bool OpponentWithin(float metres) override { return Ask<bool>(pes_fn_140A4E250, teams_, man_, metres, uint8_t{0}); }
  float BoxLine() override { return At<float>(At<uint64_t>(Main() + pes::touch::kMainField) + kFieldBoxLine); }

  float GoalAreaHalfWidth() override { return At<float>(At<uint64_t>(Main() + pes::touch::kMainField) + kFieldGoalAreaHalfWidth); }
  uint32_t SidesManOnTheBall(int side) override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side); }
  float DistanceToBallSquared(uint32_t player) override { return Ask<float>(pes_fn_1404C8E60, analysis_, player); }
  int OtherSideOf(int side) override {
    At<int32_t>(Slot(kSideAt)) = side;
    return Ask<int32_t>(pes_fn_140456EA0, Slot(kSideAt));
  }
  uint32_t NearestToHim(int side, int at) override {
    // Signed, as PES: a negative man reads before the first list.
    const uint64_t row = int32_t(man_) < int32_t(pes::stop_first::kPlayers) ? uint64_t(int64_t(int32_t(man_))) : 0;
    return At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisDistances + row * pes::touch::kDistancesBytes).men[side][at].number;
  }
  float BearingOf(uint32_t from, uint32_t to) override { return Ask<float>(pes_fn_140439FE0, analysis_, from, to); }

 private:
  int OtherSide() const { return (man_ >= pes::stop_first::kTeamSize && man_ < pes::stop_first::kPlayers) ^ 1; }
  const pes::touch::Event& LastTouch() { return pes::touch::EventBack(s_, teams_, 0); }
  uint64_t Team() { return pes::touch::TeamOf(s_, man_ >= pes::stop_first::kTeamSize && man_ < pes::stop_first::kPlayers); }
  uint64_t Slot(uint64_t at) { return AddressOf(scratch_[0]) + at; }
  alignas(16) uint8_t scratch_[0x100] = {};  // what is handed to PES's functions lies in it
  int Zone(uint64_t point) { return Ask<int32_t>(pes_fn_140A4D2C0, teams_, point, uint8_t(At<uint8_t>(Team() + pes::touch::kTeamForward))); }
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  const pes::touch::Motion& MotionOf(uint32_t player) { return pes::touch::MotionOf(s_, player); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const uint64_t analysis_;
};

// A rule run as PES's function: arguments out of the registers first, then a stack of its own.
template <class Rule>
void Answer(PesState& s, Rule rule) {
  const uint64_t teams = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  Memory match(s, teams, man);
  const bool yes = rule(match);
  s.gpr[RAX] = yes;
}
void PassGoesToHim(PesState& s) {
  const StackRoom room(s, 0x88);
  const bool or_a_look = uint8_t(s.gpr[R8]) != 0;
  Answer(s, [&](Memory& m) { return pes::stop_first::PassGoesToHim(m, or_a_look); });
}
void AnotherRunsThatDepth(PesState& s) {
  const StackRoom room(s, 0x88);
  Answer(s, [](Memory& m) { return pes::stop_first::AnotherRunsThatDepth(m); });
}
void PassWentShortBehindHim(PesState& s) {
  const StackRoom room(s, 0x48);
  Answer(s, [](Memory& m) { return pes::stop_first::PassWentShortBehindHim(m); });
}
void AtTheGoalAreaLine(PesState& s) {
  const StackRoom room(s, 0xd8);
  Answer(s, [](Memory& m) { return pes::stop_first::AtTheGoalAreaLine(m); });
}
void PassStopsShortOfHim(PesState& s) {
  const StackRoom room(s, 0x58);
  Answer(s, [](Memory& m) { return pes::stop_first::PassStopsShortOfHim(m); });
}
void LongPassHeIsNotRunningOnTo(PesState& s) {
  const StackRoom room(s, 0x78);
  Answer(s, [](Memory& m) { return pes::stop_first::LongPassHeIsNotRunningOnTo(m); });
}
void FreeNearTheBall(PesState& s) {
  const int run = int32_t(s.gpr[R8]);
  Answer(s, [&](Memory& m) { return pes::stop_first::FreeNearTheBall(m, run); });
}
void OpenBeforeGoal(PesState& s) {
  const bool held = uint8_t(s.gpr[R8]) != 0;
  Answer(s, [&](Memory& m) { return pes::stop_first::OpenBeforeGoal(m, held); });
}

}  // namespace

PES_REPLACE_ANSWERS(1405A7D10, PassGoesToHim, 1)
PES_REPLACE_ANSWERS(14068BD90, AnotherRunsThatDepth, 1)
PES_REPLACE_ANSWERS(140692810, PassWentShortBehindHim, 1)
PES_REPLACE_ANSWERS(14068F600, AtTheGoalAreaLine, 1)
PES_REPLACE_ANSWERS(140692A00, PassStopsShortOfHim, 1)
PES_REPLACE_ANSWERS(140692580, LongPassHeIsNotRunningOnTo, 1)




