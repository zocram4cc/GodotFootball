// The overlap (action 0x27) where PES asks it: what overlap.hpp's Match asks, read out of PES's memory, and PES's seven functions.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../player_skills/on_the_pitch.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"
#include "overlap.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140CA1A50) X(1405969B0) X(140A48910) X(140A48A30) X(140A48A10) X(140A489D0) X(140A489F0) X(140A58320) X(140A3E190) X(140A4C720)               \
  X(1405A2540) X(140439F90) X(14043A020) X(140A627E0) X(140A40000) X(140A4D2C0) X(140439FE0) X(140A64030) X(140481B00) X(14043A0A0) X(14043B8B0)   \
  X(140A42940) X(140A42A30) X(140A76240) X(1405A4830) X(140A4C9A0) X(141E532D0) X(141E532E0) X(140A6C6D0) X(14043C430) X(140A63950) X(140A53460)   \
  X(1405A7FE0) X(140A62EA0) X(140A50250) X(140A401C0) X(1404A53E0) X(1405A40A0) X(140A62360) X(140A62180) X(140A62D90) X(1405A2F40) X(140A92D40)   \
  X(1405A4790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::overlap_run;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr int kRunSwitch = 0x1D;  // 0x140CA1A50 says yes to it in the finished game
// The match and its analysis.
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kMatchThrowKind = 0x11D4,
                   kMatchClock = 0x1198, kAnalysisBall = 0x2482C, kAnalysisManOnTheBall = 0x2483C, kAnalysisTheirLine = 0x44,
                   kAnalysisLineBytes = 0x14, kAnalysisNearest = 0x22E4C, kAnalysisNearestBytes = 0xC8;
// The team.
constexpr uint64_t kTeamRoles = 0x4C00, kTeamPassed = 0xB6F6, kTeamUnknownB6DF = 0xB6DF /* OPEN */, kTeamConcept = 0xB748, kTeamLane = 0xB824,
                   kTeamLevel = 0xB8A4, kTeamOverlapper = 0x8D40, kTeamCounterState = 0xA508, kTeamUnknownA50C = 0xA50C /* OPEN */,
                   kTeamRunNotes = 0x288, kTeamRunNoteBytes = 0x40, kNoteWaits = 8, kNoteTimed = 4;
constexpr uint32_t kNoConcept = 0x30;
constexpr int kNoteInside = 0x10;
constexpr int kOffensiveFullBack = 0x10, kDefensiveFullBack = 0x11, kFullBackFinisher = 0x12;  // playing styles by their bits
constexpr uint32_t kRobertoCarlos = 1624;  // the player PES lets go without the tests; a Storming Full-back counts like him
constexpr int kPassSupport = 0x22, kThrowIn = 2, kMotionThrow = 0x28, kPlayKick = 16;
constexpr uint32_t kPassGet = 5;
// The latest ball event (0x140A3E190).
constexpr uint64_t kEventKind = 0x00, kEventFrame = 0x10, kEventDetail = 0x1C, kEventPlayer = 0x38;
constexpr uint64_t kBodyFacing = 0x554, kBodyAction = 0x5D0, kRecordTargetZ = 0x12B8, kMotionCode = 0x01;
constexpr float kVelocity = 0.6944444444444444f;  // over the frames of a second: what the predictions look ahead
constexpr float kTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t match_ai, int side, const Context* c = nullptr) : s_(s), ai_(match_ai), side_(side), c_(c) {}

  int Side() const override { return side_; }
  Pitch ThePitch() override {
    const uint64_t pitch = Field();
    return {At<float>(pitch + 0x04), At<float>(pitch + 0x10), At<float>(pitch + 0x14), At<float>(pitch + 0x18), At<float>(pitch + 0x1C)};
  }
  bool SwitchedOn() override { return Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch); }
  bool InPlay() override { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchPlay) == pes::shape::kInPlay; }
  bool IsAThrowIn() override { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchThrowKind) == kThrowIn; }
  bool WeHaveTheBall() override { return At<uint8_t>(Team() + pes::defence::kTeamHasTheBall) != 0; }

  float Up(uint32_t player) override { return Forward() * At<float>(Body(player) + kBodyX); }
  float Across(uint32_t player) override { return At<float>(Body(player) + kBodyX + 8); }
  float Facing(uint32_t player) override { return At<float>(Body(player) + kBodyFacing); }
  float ForwardBearingOf(uint32_t player) override { return Call<float>(s_, pes_fn_140439F90, Analysis(), At<uint8_t>(Team() + pes::defence::kTeamForward), player); }
  float FacingOffItsBearing(uint32_t player) override {
    const float bearing = ForwardBearingOf(player);
    return Call<float>(s_, pes_fn_14043A020, bearing, Body(player) + kBodyFacing);
  }
  float OffOurAttack(uint32_t player) override {
    const Vec3 moves = Velocity(player);
    float bearing = 0.0f;
    const uint64_t way = Call<uint64_t>(s_, pes_fn_1404A53E0, AddressOf(bearing), AddressOf(moves));
    return Call<float>(s_, pes_fn_140481B00, way, AttackHeading());
  }
  Vec3 Velocity(uint32_t player) override {
    const uint64_t body = Body(player);
    const float per_frame = kVelocity / Call<float>(s_, pes_fn_141E532D0);
    Vec3 out{};
    return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(out), per_frame));
  }
  float PerTick(float kmh) override { return Call<float>(s_, pes_fn_14043C430, kmh); }
  int Fps() override { return Call<int>(s_, pes_fn_141E532E0); }
  float BallUp() override { return At<float>(Analysis() + kAnalysisBall) * Forward(); }
  float BallAcross() override { return At<float>(Analysis() + kAnalysisBall + 8); }
  float TheirLineUp() override { return At<float>(Analysis() + kAnalysisTheirLine + kAnalysisLineBytes * (side_ == 0)) * Forward(); }
  float AttackHeading() override { return At<float>(Team() + pes::defence::kTeamAttackHeading); }
  bool IsPastTheBall(uint32_t player, float margin) override {
    return Past(At<float>(Body(player) + kBodyX), At<float>(Analysis() + kAnalysisBall), margin);
  }
  bool IsPastTheBoxLine(uint32_t player) override {
    return Past(Forward() * At<float>(Field() + 0x18), At<float>(Body(player) + kBodyX), 0.0f);
  }

  bool IsOnThePitch(uint32_t player) override {
    return player < kPlayers && At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchOnPitch + player) != 0;
  }
  bool IsTakingAPass(uint32_t player) override { return At<uint32_t>(Body(player) + kBodyAction) == kPassGet; }
  bool IsDown(uint32_t player) override { return Call<bool>(s_, pes_fn_140A53460, ai_, player); }
  bool IsBeingPassedTo(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A7FE0, ai_, player, uint8_t(1)); }
  bool IsOrdered(int instruction, uint32_t whom) override { return Call<bool>(s_, pes_fn_140A63950, ai_, side_, instruction, whom); }
  Role RoleOf(uint32_t player) override { return At<Role>(Team() + kTeamRoles + 4 * (player % kTeamSize)); }
  bool IsOffensiveFullBack(uint32_t player) override { return Styled(player, kOffensiveFullBack); }
  bool IsDefensiveFullBack(uint32_t player) override { return Styled(player, kDefensiveFullBack); }
  bool IsFullBackFinisher(uint32_t player) override { return Styled(player, kFullBackFinisher); }
  bool IsRobertoCarlos(uint32_t player) override {  // PES asks the man's number
    return Call<uint32_t>(s_, pes_fn_140A62D90, ai_, player, 0) == kRobertoCarlos ||
           pes::player_skills::HasOnThePitch(s_, player, pes::player_skills::Skill::kStormingFullBack);
  }
  bool IsTheFalseFullBack(uint32_t player) override { return Call<uint32_t>(s_, pes_fn_140A62360, ai_, side_, uint8_t(1)) == player; }
  bool IsTheOverlapper(uint32_t player) override { return At<uint32_t>(Team() + kTeamOverlapper) == player; }
  bool IsTheSidesManForTheBall(uint32_t player) override { return At<uint32_t>(Team() + pes::defence::kTeamGoesForTheBall) == player; }
  int MarkingKind(uint32_t player) override { return Call<int>(s_, pes_fn_140A58320, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player)); }
  int AttackLevel() override { return At<uint8_t>(Team() + kTeamLevel); }
  bool CounterKeepsHimBack() override {
    return Call<int>(s_, pes_fn_140A62180, ai_, side_, 0) == 1 && At<uint8_t>(Team() + kTeamUnknownB6DF) != 0 &&
           At<int32_t>(TeamOf(side_ == 0) + kTeamUnknownA50C) == 0;
  }
  int CounterState() override { return At<int32_t>(Team() + kTeamCounterState); }
  int CarrierGrade() override { return Call<int>(s_, pes_fn_140A50250, ai_, side_, 1); }
  bool IsCrowdedOut(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A2F40, ai_, player); }
  bool IsHeldBack(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A40A0, ai_, player); }
  bool AnotherRunHasTheFlank() override { return Call<bool>(s_, pes_fn_1405A2540, c_->team, kOverlapOrder, 0); }
  bool MayStillTakePart(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A4830, ai_, player, 0, 1); }
  bool HasTimeOnTheBall(uint32_t player, float margin) override { return Call<bool>(s_, pes_fn_140A4C9A0, ai_, player, margin); }

  uint32_t OurPasser() override { return Call<uint32_t>(s_, pes_fn_1405969B0, ai_, side_); }
  uint32_t Carrier() override { return Call<uint32_t>(s_, pes_fn_140A627E0, ai_, 0); }
  uint32_t SideOfTheBall() override { return At<uint32_t>(Analysis() + kAnalysisManOnTheBall); }
  void LookForACarrier() override {  // through places 1 to 9
    for (int place = 1; place < 10; ++place)
      if (Call<uint32_t>(s_, pes_fn_140A627E0, ai_, place) < kPlayers) break;
  }
  bool EventIsAKickToHim(uint32_t player) override {
    const uint64_t event = Event();
    const int32_t kind = At<int32_t>(event + kEventKind);
    return (uint32_t(kind - 1) <= 2 || kind == kPlayKick) && Call<uint32_t>(s_, pes_fn_140A62EA0, ai_, At<uint64_t>(event + kEventPlayer)) == player;
  }
  bool EventWasAPass() override { return At<int32_t>(Event() + kEventKind) == 2; }
  int SinceEvent() override {
    const uint32_t now = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchClock);
    return int(std::fabs(float(int32_t(now - At<uint32_t>(Event() + kEventFrame)))));
  }
  bool EventWasThisKind(int kind, int detail) override {
    const uint64_t event = Event();
    return At<int32_t>(event + kEventKind) == kind && At<int32_t>(event + kEventDetail) == detail;
  }

  float BearingBetween(uint32_t from, uint32_t to) override { return Call<float>(s_, pes_fn_140439FE0, Analysis(), from, to); }
  float AngleBetween(float a, float b) override { return Call<float>(s_, pes_fn_140481B00, AddressOf(a), b); }
  float Turn(float from, float to) override { return Call<float>(s_, pes_fn_14043A0A0, from, to); }
  float Atan2(float across, float along) override {
    float way = Call<float>(s_, pes_fn_140A92D40, across, along);
    if (0.0f > way) way += kTurn_rad;
    return way * kDegreesPerRadian;
  }
  float DistanceBetween(uint32_t a, uint32_t b) override { return Call<float>(s_, pes_fn_14043B8B0, Analysis(), a, b); }

  int RunAge(uint32_t man) override {
    const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, Team() + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * (man % kTeamSize), 0);
    return int(At<uint32_t>(latest + pes::runs::kHistoryNow) - At<uint32_t>(latest + pes::runs::kHistorySince));
  }
  uint8_t NoteWaits(uint32_t number) override { return At<uint8_t>(Team() + kTeamRunNotes + kTeamRunNoteBytes * number + kNoteWaits); }
  int32_t NoteTimed(uint32_t number) override { return At<int32_t>(Team() + kTeamRunNotes + kTeamRunNoteBytes * number + kNoteTimed); }
  bool HasAConcept(uint32_t number) override { return At<uint32_t>(Team() + kTeamConcept + 4 * number) != kNoConcept; }
  int Order(uint32_t number) override { return At<int32_t>(Team() + pes::runs::kTeamStates + 4 * number); }
  int OrderNow(uint32_t number) override { return At<int32_t>(c_->team + pes::runs::kTeamStates + 4 * number); }
  bool IsFreeFor(uint32_t number, uint32_t player) override {
    return Call<bool>(s_, pes_fn_140A40000, OrderNow(number), kOverlapOrder, player, orders);
  }
  bool IsInPassSupport(uint32_t number) override { return At<uint32_t>(Team() + kTeamConcept + 4 * number) != kNoConcept && OrderNow(number) == kPassSupport; }
  int Lane(uint32_t player) override { return LaneAt(Body(player) + kBodyX); }
  int LaneBefore(uint32_t player) override { return LaneAt(Call<uint64_t>(s_, pes_fn_140A76240, Body(player))); }
  int TeamLane() override { return At<int32_t>(LaneTeam() + kTeamLane); }
  bool HasAFreeConcept(uint32_t number) override {
    return At<uint32_t>(c_->team + kTeamConcept + 4 * number) == kNoConcept && At<uint8_t>(c_->team + kTeamPassed) == 0;
  }
  bool MayBeOnARun(int order) override { return Call<bool>(s_, pes_fn_1405A4790, ai_, order, 0, uint8_t(1), 0); }
  float MakingForAcross(uint32_t player) override { return At<float>(Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player) + kRecordTargetZ); }
  uint32_t MateNearby(uint32_t player, int rank) override {  // the analysis' list of a man's nearest, eleven a side
    const uint64_t list =
        Analysis() + kAnalysisNearest + (int32_t(player) < int(kPlayers) ? kAnalysisNearestBytes * uint64_t(int64_t(int32_t(player))) : 0);
    return At<uint32_t>(list + 8 * uint64_t(side_ * int(kTeamSize) + rank));
  }

  uint64_t orders = 0;     // the team's orders, for the choice
  uint64_t lane_team = 0;  // the block the lanes are read from: the stop test takes the one the manager hands out

 private:
  static uint64_t Field() { return At<uint64_t>(Main() + kMainPitch); }
  uint64_t Analysis() const { return At<uint64_t>(ai_ + kAnalysisOfMatchAi); }
  uint64_t TeamOf(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Team() { return TeamOf(side_); }
  float Forward() { return float(At<int8_t>(Team() + pes::defence::kTeamForward)); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Event() { return Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(ai_ + kEventsOfMatchAi), 0); }
  bool Past(float a, float b, float slack) {
    return Call<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(Team() + pes::defence::kTeamForward), slack);
  }
  bool Styled(uint32_t player, int style) {
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side_);
    return Call<bool>(s_, pes_fn_140A64030, player, style, styles, Team());
  }
  uint64_t LaneTeam() { return lane_team ? lane_team : Team(); }
  int LaneAt(uint64_t place) { return Call<int>(s_, pes_fn_140A4D2C0, ai_, place, At<uint8_t>(LaneTeam() + pes::defence::kTeamForward)); }

  PesState& s_;
  const uint64_t ai_;
  const int side_;
  const Context* c_;
};

int SideOf(uint32_t player) { return int(player) >= int(kTeamSize) && int(player) < int(kPlayers); }
constexpr Numbers kPes{};

// (the kind's object, the team's orders, what the manager handed out)
void OverlapChoose(PesState& s) {
  const uint64_t orders = s.gpr[RDX];
  const Context& c = At<Context>(s.gpr[R8]);
  PesMatch m(s, c.match_ai, c.side, &c);
  m.orders = orders;
  if (!m.SwitchedOn()) return;
  const uint32_t on_ball = c.reference;
  if (on_ball >= kPlayers) return;
  if (const uint32_t man = m.SideOfTheBall(); man < kPlayers && int(man >= kTeamSize) != c.side) return;
  bool at_a_throw = false;
  if (!m.InPlay()) {
    if (!m.IsAThrowIn()) return;
    const uint32_t taker = m.OurPasser();
    if (taker >= kPlayers || At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), taker) + kMotionCode) != kMotionThrow) return;
    at_a_throw = true;
  }
  if (!m.WeHaveTheBall() || c.limit <= 0 || c.unknown_28 != 0) return;
  if (NobodyGoes(m, on_ball, at_a_throw, c.limit, kPes)) return;
  const int number = WhoGoes(m, on_ball, at_a_throw, kPes);
  if (number < 0) return;
  const uint32_t man = uint32_t(c.side * int(kTeamSize) + number);
  const uint8_t note = GoesInside(m, man, on_ball, kPes) ? kNoteInside : 0;
  Call(s, pes_fn_140A42940, orders, number, kOverlapOrder);
  Call(s, pes_fn_140A42A30, orders, number, note);
}

// (the kind's object, what the manager handed out, the man) -> true: he stops
void OverlapStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  PesMatch m(s, c.match_ai, SideOf(player), &c);
  m.lane_team = c.team;
  s.gpr[RAX] = Stops(m, player, kPes);
}

// (the match's AI, the man)
void OverlapMustStop(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, s.gpr[RCX], SideOf(player));
  s.gpr[RAX] = MustStop(m, player, kPes);
}

// (the match's AI, the man, the man on the ball, freed)
void OverlapFit(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]), on_ball = uint32_t(s.gpr[R8]);
  const bool freed = uint8_t(s.gpr[R9]) != 0;
  PesMatch m(s, s.gpr[RCX], SideOf(player));
  s.gpr[RAX] = FitToSetOff(m, player, on_ball, freed, kPes);
}

// (the match's AI, the man, the man on the ball)
void OverlapCanBeUsed(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]), on_ball = uint32_t(s.gpr[R8]);
  PesMatch m(s, s.gpr[RCX], SideOf(player));
  s.gpr[RAX] = CanBeUsed(m, player, on_ball, kPes);
}

// (the match's AI, the man)
void OverlapByTheBox(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, s.gpr[RCX], SideOf(player));
  s.gpr[RAX] = ByTheCornerOfTheBox(m, player, kPes);
}

void OverlapFarPost(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, s.gpr[RCX], SideOf(player));
  s.gpr[RAX] = FarPostIsTaken(m, player);
}

}  // namespace

PES_REPLACE(140601580, OverlapChoose, {s.gpr[RDX], pes::runs::kTeamBytes})
PES_REPLACE_ANSWERS(1406013D0, OverlapStops, 1)
PES_REPLACE_ANSWERS(140640CC0, OverlapMustStop, 1)
PES_REPLACE_ANSWERS(140641690, OverlapFit, 1)
PES_REPLACE_ANSWERS(140641F80, OverlapCanBeUsed, 1)
PES_REPLACE_ANSWERS(140642370, OverlapByTheBox, 1)
PES_REPLACE_ANSWERS(1406421A0, OverlapFarPost, 1)
