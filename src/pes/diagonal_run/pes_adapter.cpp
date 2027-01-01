// The diagonal run (action 0x21) where PES asks it: what diagonal.hpp's Match asks, read out of PES's memory, and PES's functions.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"
#include "diagonal.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140CA1A50) X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A627E0) X(140A50250) X(1406405C0) X(140A53DA0) X(14043A0A0) X(14043A020)   \
  X(141E532D0) X(141E5D4C0) X(140A401C0) X(140A63020) X(140599D90) X(140A714E0) X(140A40000) X(140A40050) X(140A4E120) X(1405A7FE0)   \
  X(1406966A0) X(140A580A0) X(1405A4830) X(140593BD0) X(140A58320) X(140A6C6D0) X(1404C8DC0) X(140A62850) X(140A4C9A0)   \
  X(140596C30) X(14059A1F0) X(140A92D40) X(140A4E720) X(140615AC0) X(140A79640) X(140A6C780) X(14046F230) X(140A6CF70) X(14042D470) X(1404AB8E0)   \
  X(140A6E340) X(14124DAD0) X(140A53460) X(14050F560) X(140A76240) X(140439FE0) X(140A4C720) X(14043C430) X(140696E70) X(140A489D0) X(140A64030) X(1406171C0) X(1405C0F00) X(140A57450) X(140439F90) X(140A8F7C0) X(140439E50) X(140A6E6B0) X(140A760E0) X(140439EF0) X(140617480) X(140612FC0) X(140458740) X(140A71260) X(140695310) X(140695550) X(140695D60) X(1405A3080) X(140612D70) X(1404C8EA0) X(140A63950)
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
using namespace pes::diagonal_run;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMainBall = 0x40, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C,
                   kAnalysisNamedAny = 0x24D38, kAnalysisNamed = 0x24D44, kAnalysisLines = 20;
constexpr uint64_t kTeamRoles = 0x4C00, kTeamRoleGate = 0xC48, kTeamManForTheBall = 0x78, kTeamMustRun = 0xB6E0, kTeamHoldsBack = 0x8C1F;
constexpr uint64_t kAnalysisCrowd = 0x2470C, kTeamSheetAcross = 0x48FC, kGiftStrongFoot = 0x34;
constexpr uint64_t kTeamNotes = 0x288, kTeamNoteBytes = 0x40;
constexpr uint64_t kAnalysisManOnTheBall = 0x2483C, kAnalysisNearest = 0x22E4C, kAnalysisNearestBytes = 0xC8;
constexpr uint64_t kBodyFacing = 0x554, kMotionCode = 0x01, kMotionFlags = 0x08, kAnalysisTheirLine = 0x44, kStylesRuns = 0x5D8, kTeamOwnMan = 0x4B40, kTeamJobs = 0xB748;
constexpr int kRunSwitch = 0x1F, kRunSettings = 0xBD;
constexpr float kVelocity = 0.6944444444444444f;
constexpr uint64_t kRunMen = 0x288, kRunKind = 0x28C, kRunPoint = 0x290, kRunHow = 0xE5;  // of the run's object

class PesMatch : public Match {
 public:
  // team: the block the searches are asked with.
  PesMatch(PesState& s, const Context& c, uint64_t team) : s_(s), c_(c), team_(team) {}

  int Side() const override { return c_.side; }
  bool RunIsSwitchedOn() override { return Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch); }
  bool InPlay() override { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchPlay) == pes::shape::kInPlay; }
  bool WeHaveTheBall() override { return At<uint8_t>(Ours() + pes::defence::kTeamHasTheBall) != 0; }
  bool MustRunRegardless() override { return At<uint8_t>(Ours() + kTeamMustRun) != 0; }
  uint32_t Carrier() override { return Call<uint32_t>(s_, pes_fn_140A627E0, c_.match_ai, 0); }
  bool IsUrgedOn() override { return Call<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 0) > 0; }
  uint32_t TeamsManForTheBall() override { return At<uint32_t>(Ours() + kTeamManForTheBall); }
  int RoleOf(uint32_t number) override { return At<int32_t>(Ours() + kTeamRoles + 4 * number); }
  bool PassesTheRoleGate(uint32_t player) override { return Call<bool>(s_, pes_fn_1406405C0, c_.match_ai, Ours() + kTeamRoleGate, player, 1); }
  float Across(uint32_t player) override { return At<float>(Body(player) + kBodyX + 8); }
  float BallAcross() override { return At<float>(Analysis() + kAnalysisBall + 8); }
  float PitchGoalAreaHalfWidth() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + 0x1C); }
  float PitchHalfWidth() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + 0x04); }
  bool BallInHisCone(uint32_t player, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A53DA0, c_.match_ai, player, Analysis() + kAnalysisBall, At<float>(Ours() + pes::defence::kTeamAttackHeading), cone,
                      reach, 0.0f);
  }
  int Motion(uint32_t player) override { return At<uint8_t>(MotionRecord(player) + kMotionCode); }
  float Facing(uint32_t player) override { return At<float>(Body(player) + kBodyFacing); }
  float AttackHeading() override { return At<float>(c_.team + pes::defence::kTeamAttackHeading); }
  float Turn(float from, float to) override { return Call<float>(s_, pes_fn_14043A0A0, from, to); }
  float AngleBetween(float a, float b) override {
    const float other = b;
    return Call<float>(s_, pes_fn_14043A020, a, AddressOf(other));
  }
  bool IsTheReference(uint32_t player) override { return c_.reference == player; }
  uint32_t Reference() override { return c_.reference; }
  float FpsAsFloat() override { return Call<float>(s_, pes_fn_141E532D0); }
  int RunAge(uint32_t number) override {
    const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, Ours() + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * number, 0);
    return int(At<uint32_t>(latest + pes::runs::kHistoryNow) - At<uint32_t>(latest + pes::runs::kHistorySince));
  }
  bool IsDown(uint32_t player) override { return Call<bool>(s_, pes_fn_140A53460, c_.match_ai, player); }
  bool IsTakenUp(uint32_t player) override { return Call<bool>(s_, pes_fn_14050F560, Record(player)); }
  int NoteOfHisRun(uint32_t number) override { return At<uint8_t>(c_.team + kTeamNotes + kTeamNoteBytes * number); }
  float GoingAcross(uint32_t player) override { return At<float>(Call<uint64_t>(s_, pes_fn_140A76240, Body(player)) + 8); }
  float Bearing(uint32_t from, uint32_t to) override { return Call<float>(s_, pes_fn_140439FE0, Analysis(), from, to); }
  bool IsBeyondTheBall(uint32_t player, float margin) override {
    return Call<bool>(s_, pes_fn_140A4C720, At<float>(Body(player) + kBodyX), At<float>(Analysis() + kAnalysisBall),
                      At<uint8_t>(c_.team + pes::defence::kTeamForward), margin);
  }
  float PitchOuterLine() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + 0x20); }
  float SprintPerTick(float kmh) override { return Call<float>(s_, pes_fn_14043C430, kmh); }
  float SpeedInAll(uint32_t player) override {
    const uint64_t body = Body(player);
    const float per = kVelocity / FpsAsFloat();
    Vec3 out{};
    const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(out), per));
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  bool EndsAnyway(uint32_t player) override { return Call<bool>(s_, pes_fn_140696E70, c_.match_ai, player); }

  uint32_t LeftOutOfPoints() override { return Call<uint32_t>(s_, pes_fn_140A63020, c_.match_ai, c_.side); }
  void AskBeforePoints() override { Call(s_, pes_fn_140599D90, c_.match_ai, c_.side); }
  uint32_t InOrderOfRank(int nth) override { return At<uint32_t>(Measures() + 8 * uint64_t(c_.side * int(kTeamSize) + nth)); }
  float MeasureOf(uint32_t player) override { return pes::runs::MeasureOf(Measures(), player); }
  int Order(uint32_t number) override { return At<int32_t>(team_ + pes::runs::kTeamStates + 4 * number); }
  bool IsFree(uint32_t order, uint32_t player) override { return Call<bool>(s_, pes_fn_140A40000, order, kDiagonalOrder, player, team_); }
  bool MotionFlag(uint32_t player, int bit) override { return (At<uint64_t>(MotionRecord(player) + kMotionFlags) >> bit) & 1; }
  uint32_t SinceLast(uint32_t player, int order) override { return Call<uint32_t>(s_, pes_fn_140A4E120, c_.match_ai, player, order); }
  bool IsBusy(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A7FE0, c_.match_ai, player, 1); }
  bool PointFor(uint32_t player, Vec3& point) override { return Call<bool>(s_, pes_fn_1406966A0, c_.match_ai, player, AddressOf(point)); }
  int OrderGroup(int order) override { return Call<int>(s_, pes_fn_140A40050, order); }
  bool HoldsBack(uint32_t number) override { return At<uint8_t>(c_.team + kTeamHoldsBack + number) != 0; }
  int PositionClass(uint32_t player) override { return Call<uint8_t>(s_, pes_fn_140A580A0, Record(player)); }
  bool MayStillTakePart(uint32_t player) override { return Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, player, 0, 1); }
  bool IsNamed(uint32_t number) override {
    return At<uint8_t>(Analysis() + kAnalysisNamedAny) != 0 && ((At<int32_t>(Analysis() + kAnalysisNamed) >> number) & 1) != 0;
  }
  bool MayRunBehind(uint32_t player) override { return Call<bool>(s_, pes_fn_140593BD0, c_.match_ai, player); }
  int Tracked(uint32_t player) override { return Call<int>(s_, pes_fn_140A58320, Record(player)); }
  float Speed(uint32_t player) override {
    const uint64_t body = Body(player);
    const float per = kVelocity / FpsAsFloat();
    Vec3 out{};
    const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(out), per));
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  float SpeedSquared(uint32_t player) override {
    const uint64_t body = Body(player);
    const float per = kVelocity / FpsAsFloat();
    Vec3 out{};
    const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(out), per));
    return v.z * v.z + v.x * v.x;
  }
  float Course(uint32_t player) override {
    const uint64_t body = Body(player);
    return Call<float>(s_, pes_fn_140458740, body, kVelocity / FpsAsFloat());
  }
  float PerTickToo(float kmh) override { return Call<float>(s_, pes_fn_1404C8DC0, kmh); }
  Vec3 GoingTo(uint32_t player) override { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A76240, Body(player))); }
  bool IsUnderWay(uint32_t player) override { return Call<uint8_t>(s_, pes_fn_140A6E6B0, Body(player)) > 1; }
  float LeftToGo(uint32_t player) override {
    const uint64_t body = Body(player);
    return Call<float>(s_, pes_fn_140A760E0, body, body + kBodyX);
  }
  float BearingFrom(const Vec3& from, const Vec3& to) override { return Call<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  bool OpponentInConeClose(uint32_t of, float bearing, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, of, bearing, cone, reach, uint8_t(0), uint8_t(1), 0.0f);
  }
  Vec3 PlaceHeRunsTo(uint32_t player, float side) override {
    Vec3 out{};
    Call(s_, pes_fn_140695D60, AddressOf(out), c_.match_ai, settings_first_, player, Body(player) + kBodyX, side);
    return out;
  }
  uint32_t ManByTheAnalysis() override { return At<uint32_t>(Analysis() + kAnalysisManOnTheBall); }
  uint32_t MateInHisList(uint32_t player, int nth) override {
    const uint64_t list = Analysis() + kAnalysisNearest +
                          (int32_t(player) < int(kPlayers) ? kAnalysisNearestBytes * uint64_t(int64_t(int32_t(player))) : 0);
    return At<uint32_t>(list + 8 * uint64_t(c_.side * int(kTeamSize) + nth));
  }
  bool MayTakePart(uint32_t player, int a, int b) override { return Call<bool>(s_, pes_fn_1405A4830, c_.match_ai, player, a, b); }
  bool ByItsMotion(uint32_t player) override { return Call<uint8_t>(s_, pes_fn_140A6E6B0, Body(player)) > 1; }
  float BearingOffTheMan(uint32_t on_ball) override {
    return Call<float>(s_, pes_fn_140439F90, Analysis(), int(At<int8_t>(Ours() + pes::defence::kTeamForward)), on_ball);
  }
  float BearingTable(uint32_t on_ball) override {
    const uint64_t table = Call<uint64_t>(s_, pes_fn_140A71260, Analysis(), int(At<int8_t>(Ours() + pes::defence::kTeamForward)));
    return At<float>(table + 4 * uint64_t(on_ball));
  }
  void AdjustSide(uint32_t player, float& side) override {
    Call(s_, pes_fn_140695310, c_.match_ai, player, AddressOf(side));
    Call(s_, pes_fn_140695550, c_.match_ai, player, AddressOf(side));
  }
  bool BallIsBeyond(uint32_t player, float margin) override {
    return Call<bool>(s_, pes_fn_140A4C720, At<float>(Analysis() + kAnalysisBall), At<float>(Body(player) + kBodyX),
                      At<uint8_t>(Ours() + pes::defence::kTeamForward), margin);
  }
  float PerTick(float kmh) override { return Call<float>(s_, pes_fn_1404C8DC0, kmh); }
  uint32_t MarkerOf(uint32_t player) override { return Call<uint32_t>(s_, pes_fn_140A62850, c_.match_ai, player); }
  bool HasTimeOnTheBall(uint32_t player) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, 0.0f); }
  void PlaceToAimAt(uint32_t player, Vec3& place) override { Call(s_, pes_fn_140596C30, AddressOf(place), c_.match_ai, player); }
  float FarnessOfPlace(uint32_t player, const Vec3& place) override {
    return Call<float>(s_, pes_fn_14059A1F0, c_.match_ai, player, AddressOf(place));
  }
  Vec3 Place(uint32_t player) override { return At<Vec3>(Body(player) + kBodyX); }
  Vec3 BallPlace() override { return At<Vec3>(Analysis() + kAnalysisBall); }
  float ArcTangent(float x, float z) override { return Call<float>(s_, pes_fn_140A92D40, x, z); }
  bool OpponentInCone(uint32_t of, float bearing, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, of, bearing, cone, reach, uint8_t(0), uint8_t(0), 0.0f);
  }
  bool PassLooksOn(uint32_t player) override { return Call<bool>(s_, pes_fn_140615AC0, AddressOf(c_), player); }
  float Forward() override { return float(At<int8_t>(c_.team + pes::defence::kTeamForward)); }
  void Sort(Ranking& list) override { Call(s_, pes_fn_140A79640, AddressOf(list), 0); }
  int StrongFoot(uint32_t player) override {
    return At<uint8_t>(Call<uint64_t>(s_, pes_fn_14124DAD0, Record(player)) + kGiftStrongFoot);
  }
  uint32_t ManARunToAPointIsOff() override { return Call<uint32_t>(s_, pes_fn_140A63020, c_.match_ai, c_.side); }
  float CrowdValue(uint32_t player) override { return pes::runs::MeasureOf(Analysis() + kAnalysisCrowd, player); }
  float Up(uint32_t player) override { return Forward() * At<float>(Body(player) + kBodyX); }
  float BallUp() override { return Forward() * At<float>(Analysis() + kAnalysisBall); }
  float PitchBoxLine() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + 0x18); }
  bool ManInCone(uint32_t of, uint32_t at, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A53DA0, c_.match_ai, of, Body(at) + kBodyX, AttackHeading(), cone, reach, 0.0f);
  }
  bool HasManInHisCone(uint32_t of, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, of, AttackHeading(), cone, reach, uint8_t(0), uint8_t(1), 0.0f);
  }
  bool IsLevelWith(uint32_t player, float margin) override { return Call<bool>(s_, pes_fn_140A4C9A0, c_.match_ai, player, margin); }
  float DistanceSquared(uint32_t a, uint32_t b) override { return Call<float>(s_, pes_fn_1404C8EA0, Analysis(), a, b); }
  bool AskBeforeSheet(uint32_t player, int what) override { return Call<bool>(s_, pes_fn_140A63950, c_.match_ai, c_.side, what, player); }
  float SheetAcross(uint32_t number) override { return At<float>(c_.team + kTeamSheetAcross + 12 * number); }

  const Settings& RunSettings() override {
    const uint64_t settings_ = Call<uint64_t>(s_, pes_fn_141E5D4C0, c_.registry, kRunSettings);
    if (!settings_first_) settings_first_ = settings_;
    return At<Settings>(settings_);
  }
  bool IsOnThePitch(uint32_t player) override { return At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + pes::shape::kMatchOnPitch + player) != 0; }
  uint32_t TeamsOwnMan() override { return At<uint32_t>(c_.team + kTeamOwnMan); }
  int Job(uint32_t number) override { return At<int32_t>(Ours() + kTeamJobs + 4 * number); }
  bool HasStyle(uint32_t player, int style) override {
    styles_ = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c_.side);
    return Call<bool>(s_, pes_fn_140A64030, player, style, styles_, c_.team);
  }
  bool MayAnyway(uint32_t player) override { return Call<bool>(s_, pes_fn_1406171C0, AddressOf(c_), player); }
  float UpOfTheirLine() override {
    return At<float>(Analysis() + kAnalysisTheirLine + kAnalysisLines * uint64_t(uint32_t(c_.side) <= 1 ? c_.side == 0 : 0)) * Forward();
  }
  bool StylesAllowRuns() override { return At<uint32_t>(styles_ + kStylesRuns) != 0; }
  bool IsToldTo(uint32_t player, int order) override { return Call<bool>(s_, pes_fn_1405C0F00, c_.match_ai, player, order); }
  float BallCourse() override {
    float velocity[4] = {}, out[4] = {};
    const uint64_t going = Call<uint64_t>(s_, pes_fn_140A57450, At<uint64_t>(Main() + kMainBall), AddressOf(velocity), 0);
    return At<float>(Call<uint64_t>(s_, pes_fn_14046F230, going, AddressOf(out)));
  }
  float BearingOffThePasser() override {
    return Call<float>(s_, pes_fn_140439F90, Analysis(), At<uint8_t>(Ours() + pes::defence::kTeamForward), c_.reference);
  }
  Vec3 BallPlaceIn(float seconds) override {
    const uint64_t ticks = uint64_t(int64_t(FpsAsFloat() * seconds + 0.5f));
    return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6CF70, At<uint64_t>(Main() + kMainBall), ticks));
  }
  float AngleFromPlace(float course, float turn, uint32_t player) override {
    float angle = course;
    if (0.0f > angle) angle += 360.0f;
    else if (!(angle < 360.0f)) angle -= 360.0f;
    float turned[4] = {}, from[4] = {};
    float in[4] = {angle};
    Call(s_, pes_fn_140A8F7C0, AddressOf(turned), AddressOf(in), turn);
    Call(s_, pes_fn_140439E50, AddressOf(from), AddressOf(turned), Body(player) + kBodyX);
    float own = course;
    if (0.0f > own) own += 360.0f;
    else if (!(own < 360.0f)) own -= 360.0f;
    float off = own - from[0];
    if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
    return off;
  }
  bool IsShutOut(uint32_t player) override { return Call<bool>(s_, pes_fn_140617480, AddressOf(c_), player); }
  bool HasTheLine(uint32_t player) override { return Call<bool>(s_, pes_fn_140612FC0, AddressOf(c_), player); }
  bool IsTakenAlready(uint32_t player, const Vec3& place) override {
    return Call<bool>(s_, pes_fn_1405A3080, c_.match_ai, player, AddressOf(place), 0, uint8_t(1));
  }
  bool BallInConeTo(uint32_t player, float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A53DA0, c_.match_ai, player, Analysis() + kAnalysisBall, AttackHeading(), cone, reach, 0.0f);
  }
  bool PasserHasRoom(float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A4E720, c_.match_ai, c_.reference, AttackHeading(), cone, reach, uint8_t(0), uint8_t(1), 0.0f);
  }
  bool IsWorthTheEnd(uint32_t player) override { return Call<bool>(s_, pes_fn_140612D70, AddressOf(c_), player); }
  Vec3 VelocityToo(uint32_t player) override {
    const uint64_t body = Body(player);
    const float per = kVelocity / FpsAsFloat();
    Vec3 out{};
    Call(s_, pes_fn_140A6C780, body, AddressOf(out), per);
    return out;
  }
  float BearingOf(const Vec3& going) override {
    float out[4] = {};
    Call(s_, pes_fn_14046F230, AddressOf(going), AddressOf(out));
    return out[0];
  }
  float BallUpIn(float seconds) override {
    const uint64_t ticks = uint64_t(int64_t(FpsAsFloat() * seconds + 0.5f));
    return Forward() * At<float>(Call<uint64_t>(s_, pes_fn_140A6CF70, At<uint64_t>(Main() + kMainBall), ticks));
  }
  float UpOfTheLine() override { return Forward() * At<float>(Analysis() + kAnalysisLines * uint64_t(int64_t(c_.side) + 3)); }
  float ToKmh(float a_tick) override { return Call<float>(s_, pes_fn_14042D470, a_tick); }
  float BodyBearing(uint32_t player) override {
    const uint64_t body = Body(player);
    float out[4] = {};
    return At<float>(Call<uint64_t>(s_, pes_fn_1404AB8E0, body, AddressOf(out)));
  }
  bool IsKicking(uint32_t player) override { return Call<bool>(s_, pes_fn_140A6E340, At<int8_t>(MotionRecord(player) + kMotionCode)); }

 private:
  uint64_t Ours() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side); }
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  uint64_t Measures() { return Call<uint64_t>(s_, pes_fn_140A714E0, Analysis(), At<uint8_t>(team_ + pes::defence::kTeamForward)); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Record(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  uint64_t MotionRecord(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), player); }

  PesState& s_;
  const Context& c_;
  const uint64_t team_;
  uint64_t settings_first_ = 0, styles_ = 0;
};

// (what the manager handed out, the man) -> true: he may break away / he is at a point
void DiagonalFitToBreakAway(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = IsFitToBreakAway(m, player, Numbers{});
}
void DiagonalAtAPoint(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = IsAtAPoint(m, player, Numbers{});
}

// (the match's AI, the man) -> true: his run is over
void DiagonalMustEnd(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  Context c{};
  c.match_ai = ai;
  c.side = player >= kTeamSize && player < kPlayers;
  c.team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = MustEnd(m, player, Numbers{});
}

// (the run, what the manager handed out, the team) -> who may: a bit a man, or all
void DiagonalMask(PesState& s) {
  const uint64_t run = s.gpr[RCX];
  const Context& c = At<Context>(s.gpr[RDX]);
  PesMatch m(s, c, s.gpr[R8]);
  At<uint32_t>(run + kRunMen) = 0;
  Vec3 point{};
  const Chosen chosen = WhoMay(m, point, Numbers{});
  if (chosen.kind != Kind::kAnybody) {
    At<uint32_t>(run + kRunMen) = chosen.men;
    At<Kind>(run + kRunKind) = chosen.kind;
    if (chosen.kind == Kind::kToAPoint) At<Vec3>(run + kRunPoint) = point;
  }
  s.gpr[RAX] = chosen.men;
}

// (the run, out, unused, the man) -> out: where a man of a run to a point goes, else nothing
void DiagonalPoint(PesState& s) {
  const uint64_t run = s.gpr[RCX], out = s.gpr[RDX];
  const uint32_t player = uint32_t(s.gpr[R9]);
  const uint32_t number = player < kPlayers ? player % kTeamSize : 0;
  Vec3 point{};
  if ((At<int32_t>(run + kRunMen) >> number) & 1) point = At<Vec3>(run + kRunPoint);
  At<Vec3>(out) = point;
  s.gpr[RAX] = out;
}

// (the run, what the manager handed out, the man) -> true: he stops
void DiagonalStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = Stops(m, player, Numbers{});
}

// (the run, what the manager handed out, the man, the team) -> the worth; the run keeps how he goes
void DiagonalWorth(PesState& s) {
  const uint64_t run = s.gpr[RCX];
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  const uint64_t team = s.gpr[R9];
  const uint32_t number = player < kPlayers ? player % kTeamSize : 0;
  if ((At<int32_t>(run + kRunMen) >> number) & 1) {
    At<uint8_t>(run + kRunHow + number) = At<uint8_t>(run + kRunKind);
    s.set_x_f32(0, Numbers{}.point_worth);
    return;
  }
  PesMatch m(s, c, team);
  constexpr uint8_t kNotSet = 0xFF;
  uint8_t how = kNotSet;
  const float worth = Worth(m, player, how, Numbers{});
  if (how != kNotSet) At<uint8_t>(run + kRunHow + number) = how;
  s.set_x_f32(0, worth);
}

// (what the manager handed out) -> true: the man on the ball can play it along a run
void DiagonalHasTheLane(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = HasTheLane(m, Numbers{});
}

// (what the manager handed out, the man) -> true: his run takes him elsewhere
void DiagonalSetElsewhere(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = IsSetElsewhere(m, player, Numbers{});
}

// (the match's AI, PES's settings of the run, the man) -> the side he runs to
void DiagonalRunSide(PesState& s) {
  const uint64_t ai = s.gpr[RCX];
  const Settings& settings = At<Settings>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  Context c{};
  c.match_ai = ai;
  c.side = int32_t(player) >= int(kTeamSize) && int32_t(player) < int(kPlayers);
  c.team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), c.side);
  PesMatch m(s, c, c.team);
  s.set_x_f32(0, RunSide(m, player, settings, Numbers{}));
}

// (what the manager handed out, the man) -> true: level with the ball beside it
void DiagonalLevelBeside(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = IsLevelBesideTheBall(m, player, Numbers{});
}

// (what the manager handed out) -> the man the run is made off
void DiagonalManOnTheBall(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = ManOnTheBall(m);
}

// (what the manager handed out, the man) -> true: the ball is not in front of him
void DiagonalNoBallInFront(PesState& s) {
  const Context& c = At<Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  PesMatch m(s, c, c.team);
  s.gpr[RAX] = HasNoBallInFront(m, player, Numbers{});
}

// (the run, what the manager handed out, the team, the mask) -> true: a man was marked
void DiagonalToAPoint(PesState& s) {
  const uint64_t run = s.gpr[RCX], men = s.gpr[R9];
  const Context& c = At<Context>(s.gpr[RDX]);
  PesMatch m(s, c, s.gpr[R8]);
  uint32_t bits = At<uint32_t>(men);
  Vec3 point{};
  const bool found = RunToAPoint(m, bits, point, Numbers{});
  if (found) {
    At<uint32_t>(men) = bits;
    At<Vec3>(run + kRunPoint) = point;
  }
  s.gpr[RAX] = found;
}

void DiagonalBehindTheMarker(PesState& s) {
  const uint64_t men = s.gpr[R9];
  const Context& c = At<Context>(s.gpr[RDX]);
  PesMatch m(s, c, s.gpr[R8]);
  uint32_t bits = At<uint32_t>(men);
  const bool found = RunBehindTheMarker(m, bits, Numbers{});
  if (found) At<uint32_t>(men) = bits;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140614290, DiagonalMask, 4, {s.gpr[RCX] + kRunMen, 0x14})
PES_REPLACE_ANSWERS(140612CF0, DiagonalPoint, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(140695800, DiagonalMustEnd, 1)
PES_REPLACE_ANSWERS(140615090, DiagonalStops, 1)
PES_REPLACE_ANSWERS(1406138B0, DiagonalManOnTheBall, 4)
PES_REPLACE_ANSWERS_A_FLOAT(140613910, DiagonalWorth, {s.gpr[RCX] + kRunHow, kTeamSize})
PES_REPLACE_ANSWERS(140613620, DiagonalHasTheLane, 1)
PES_REPLACE_ANSWERS(140615380, DiagonalSetElsewhere, 1)
PES_REPLACE_ANSWERS_A_FLOAT(1406962C0, DiagonalRunSide)
PES_REPLACE_ANSWERS(140696BA0, DiagonalLevelBeside, 1)
PES_REPLACE_ANSWERS(140615180, DiagonalFitToBreakAway, 1)
PES_REPLACE_ANSWERS(140615770, DiagonalAtAPoint, 1)
PES_REPLACE_ANSWERS(1406134C0, DiagonalNoBallInFront, 1)
PES_REPLACE_ANSWERS(140614610, DiagonalToAPoint, 1, {s.gpr[R9], 4}, {s.gpr[RCX] + kRunPoint, 12})
PES_REPLACE_ANSWERS(140614810, DiagonalBehindTheMarker, 1, {s.gpr[R9], 4})
