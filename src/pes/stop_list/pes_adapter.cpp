// Between PES's match and rules.hpp: the rules of the run stop rule's last list. Each is (the match's AI, the man) -> whether his run is over, and
// writes nothing but its own stack. What PES answers with a function of its own is asked of that function.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../defence_memory.hpp"
#include "../runs/memory.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                        \
  X(140A72E70) X(140643F50) X(140A4F210) X(140A4E720) X(1405969B0) X(140439FE0) X(1404C8EA0) X(140A4F1E0) X(140A62850) X(140A4C9A0)            \
  X(140A580A0) X(1405A4830) X(140A627E0) X(140A76240) X(140A76210) X(140439EF0) X(140A57800) X(140A92D40) X(140A401C0) X(141E532E0)            \
  X(141E532D0) X(140A6E340) X(140458740) X(140A6C6D0) X(1404C8DC0) X(140A58320) X(1405951B0) X(140596C30) X(140A4F720) X(140A4FEA0)            \
  X(140695110) X(140A75740) X(1405A8290) X(1406940F0) X(140643A30) X(140642810) X(140A714E0) X(140642D00) X(1406431E0)            \
  X(140A53DA0) X(14043B8B0) X(1404C8E60) X(140A4E250) X(140507740) X(14068CB80) X(140A75720) X(14043C430) X(140A62180) X(140A63950)      \
  X(140A489D0) X(140A64030) X(140A50250) X(1405A5FF0) X(140A4EAF0) X(14044E020) X(140A63020) X(140A8F7C0) X(140A544D0) X(14069CD40)      \
  X(140594A10) X(140A3E900) X(140A62E40) X(140653480) X(140655660) X(140A71260) X(140599FF0) X(140A72180) X(140694EE0) X(140A6E6B0)      \
  X(140A90D80) X(140A3E190) X(140A62EA0) X(140A3AF90) X(141B59E20) X(1408C75C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::stop_list::Near;
using pes::stop_list::Pitch;
using pes::stop_list::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The pitch.
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalHalfWidth = 0x08, kFieldGoalAreaLine = 0x10, kFieldGoalAreaHalfWidth = 0x14, kFieldBoxLine = 0x18,
                   kFieldBoxHalfWidth = 0x1C,
                   kFieldPenaltyMark = 0x20;
constexpr uint64_t kOrderKind = 0x28C, kOrderStride = 0x40;  // of a team, by a man's number
constexpr uint64_t kFormationPlace = 0x4B4C, kPlannedPlace = 0x46E4, kPlaceStride = 12;  // of a team, by a man's number
constexpr uint64_t kCoachsWords = 0xB748, kOwnSoonest = 0xC060;  // of a team
constexpr uint64_t kAnalysisLines = 0x68;                    // a whole x in metres, one a side
constexpr uint64_t kHeadingAt = 0x90, kWayAt = 0xA0, kSpeedAt = 0xB0, kPointAt = 0xC0, kAdjustedAt = 0xD0, kEventManAt = 0xE0;
constexpr uint64_t kCrossingAt = 0xF0, kLineFromAt = 0x100, kLineToAt = 0x110, kPathAAt = 0x120, kPathBAt = 0x130;
constexpr uint64_t kAnalysisArcs = 0x24C6A;
constexpr uint64_t kMotionMove = 0x574;                      // of a man's motion: what it moves him by in a tick
constexpr uint64_t kThinksRank = 0xB2;                       // in what 0x140A714E0 answers: each man's place in the ranking
// Where the things handed to PES's functions lie on the stack, and how much stack that takes.
constexpr uint64_t kFrame = 0x200, kWordAt = 0x40, kVectorAt = 0x50, kPlaceAt = 0x60, kForwardAt = 0x70, kOtherVectorAt = 0x80;
constexpr float kSlowest_m_s = 0.6944444f;  // 2.5 km/h: PES's measure of a man who only stands

class Asked : public pes::stop_list::Match {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man)
      : s_(s), teams_(teams), man_(man), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)), match_(pes::touch::Match()) {}

  uint32_t Man() const override { return man_; }

  float Forward() override { return At<int8_t>(Team() + pes::touch::kTeamForward); }
  float Heading() override { return At<float>(Team() + pes::touch::kTeamHeading); }
  Pitch ThePitch() const override {
    const uint64_t field = Field();
    return {At<float>(field + kFieldHalfLength),        At<float>(field + kFieldGoalHalfWidth), At<float>(field + kFieldGoalAreaLine),
            At<float>(field + kFieldGoalAreaHalfWidth), At<float>(field + kFieldBoxLine),       At<float>(field + kFieldBoxHalfWidth),
            At<float>(field + kFieldPenaltyMark)};
  }
  Vec3 Ball() const override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  Vec3 BallNow() override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Main() + pes::touch::kMainBall))); }
  Vec3 Position(uint32_t player) override { return MotionOf(player).at; }
  float Facing(uint32_t player) override { return MotionOf(player).facing; }
  Vec3 Aim(uint32_t player) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, AddressOf(MotionOf(player)))); }
  Vec3 NextPoint(uint32_t player) override {
    constexpr uint8_t kTheNext = 0xFF;
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A76210, AddressOf(MotionOf(player)), kTheNext));
  }
  float Course(uint32_t player) override {
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    return Ask<float>(pes_fn_140458740, AddressOf(MotionOf(player)), per_tick);
  }
  Vec3 Velocity(uint32_t player) override {
    const float per_tick = kSlowest_m_s / FpsAsFloat();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, AddressOf(MotionOf(player)), Slot(kVectorAt), per_tick));
  }
  Vec3 Ahead(uint32_t player, int ticks, float speed) override {
    const pes::touch::Motion& motion = MotionOf(player);
    Ask<void>(pes_fn_140A75740, AddressOf(motion), Slot(kOtherVectorAt), ticks, AddressOf(motion.at), speed, uint8_t{0});
    return At<Vec3>(Slot(kOtherVectorAt));
  }

  uint32_t ManOnTheBall() override { return Ask<uint32_t>(pes_fn_140A627E0, teams_, 0); }
  uint32_t SidesManOnTheBall(int side) override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side); }
  int TouchKind() override { return pes::touch::EventBack(s_, teams_, 0).kind; }
  bool IsOnThePitch(uint32_t player) override { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) != 0); }
  bool CanTakePart(uint32_t player) override { return Ask<bool>(pes_fn_1405A4830, teams_, player, uint8_t{0}, uint8_t{1}); }
  uint32_t NearestOpponent() override { return Ask<uint32_t>(pes_fn_140A62850, teams_, man_); }
  Near NearestOfOtherSide() override {
    const pes::touch::Ranking& nearest =
        At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisDistances + (int32_t(man_) < int32_t(kPlayers) ? int64_t(int32_t(man_)) * int64_t(pes::touch::kDistancesBytes) : 0));
    const auto& first = nearest.men[Side() ^ 1][0];
    return {first.number, first.value};
  }
  float DistanceSquared(uint32_t a, uint32_t b) override { return Ask<float>(pes_fn_1404C8EA0, analysis_, a, b); }
  float BearingBetween(uint32_t from, uint32_t to) override { return Ask<float>(pes_fn_140439FE0, analysis_, from, to); }

  int State(uint32_t number) override { return At<int32_t>(Team() + pes::runs::kTeamStates + 4 * number); }
  int OrderKind(uint32_t number) override { return At<int32_t>(Team() + kOrderKind + kOrderStride * number); }
  int ThinkState(uint32_t player) override { return Ask<int32_t>(pes_fn_140A580A0, pes::touch::InfoOf(s_, player)); }
  int ThinkGoing(uint32_t player) override { return Ask<int32_t>(pes_fn_140A58320, pes::touch::InfoOf(s_, player)); }
  int RunAge() override {
    const uint64_t entry = Ask<uint64_t>(pes_fn_140A401C0, Team() + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * Number(), 0);
    return int(At<uint32_t>(entry + pes::runs::kHistoryNow) - At<uint32_t>(entry + pes::runs::kHistorySince));
  }
  int Fps() override { return Ask<int>(pes_fn_141E532E0); }
  float FpsAsFloat() override { return Ask<float>(pes_fn_141E532D0); }
  int DoingNow(uint32_t player) override { return pes::touch::DoingOf(s_, player).action; }
  bool IsAKick(int motion) override { return Ask<bool>(pes_fn_140A6E340, motion); }

  uint32_t AreaBits(float x, float z) override {
    At<uint8_t>(Slot(kForwardAt)) = ForwardByte();
    return Ask<uint32_t>(pes_fn_140A72E70, Field(), x, z, Slot(kForwardAt));
  }
  bool IsInTheFirstArea(const Vec3& at) override { return Ask<int32_t>(pes_fn_140A4F1E0, AddressOf(at), ForwardByte()) == 0; }
  bool BallAtTheByline() override { return Ask<bool>(pes_fn_140643F50, teams_, Side()); }
  bool IsBeyondOffsideLine(float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, man_, margin); }
  bool IsBeyondTheLine(float margin) override { return Ask<bool>(pes_fn_1405951B0, teams_, man_, margin); }
  float Bearing(const Vec3& from, const Vec3& to) override { return Ask<float>(pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  float Atan2(float along_x, float along_z) override { return Ask<float>(pes_fn_140A92D40, along_x, along_z); }
  bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m) override {
    return Ask<bool>(pes_fn_140A4E720, teams_, of, bearing, cone_deg, reach_m, uint8_t{0}, uint8_t{1}, 0.0f);
  }
  float GoalBearing() override {
    return At<float>(Ask<uint64_t>(pes_fn_140A4F210, Slot(kWordAt), ForwardByte()));
  }
  void FindPlace() override { Ask<void>(pes_fn_140596C30, Slot(kPlaceAt), teams_, man_); }
  Vec3 Place() const override { return At<Vec3>(Slot(kPlaceAt)); }
  int OpponentsNearThePlace(float radius_m) override {
    return Ask<uint8_t>(pes_fn_140A4F720, teams_, Slot(kPlaceAt), Side() ^ 1, radius_m, uint8_t{0}, uint16_t{0});
  }
  int OpponentsInConeFrom(uint32_t point, float bearing, float cone_deg, float reach_m, float inner_m) override {
    return Ask<uint8_t>(pes_fn_140A4FEA0, teams_, Side() ^ 1, PointOf(point), bearing, cone_deg, reach_m, inner_m, uint8_t{1});
  }
  bool IsInConeFrom(uint32_t player, uint32_t point, float bearing, float cone_deg, float reach_m, float inner_m) override {
    return Ask<bool>(pes_fn_140A53DA0, teams_, player, PointOf(point), bearing, cone_deg, reach_m, inner_m);
  }
  float Distance(uint32_t a, uint32_t b) override { return Ask<float>(pes_fn_14043B8B0, analysis_, a, b); }
  float DistanceSquaredToBall(uint32_t player) override { return Ask<float>(pes_fn_1404C8E60, analysis_, player); }
  Vec3 FormationPlace(uint32_t number) override { return At<Vec3>(Team() + kFormationPlace + number * kPlaceStride); }
  Vec3 PlannedPlace(uint32_t number) override { return At<Vec3>(Team() + kPlannedPlace + number * kPlaceStride); }
  int OpponentsNearHim(float radius_m) override { return Ask<uint8_t>(pes_fn_140A4E250, teams_, man_, radius_m, uint8_t{0}); }
  uint32_t OpponentByDistance(uint32_t rank) override {
    return At<pes::touch::Ranking>(Ask<uint64_t>(pes_fn_140507740, analysis_, man_)).men[Side() ^ 1][rank].number;
  }
  uint32_t MateByForwardness(uint32_t rank) override {
    return At<pes::touch::Ranking>(Ask<uint64_t>(pes_fn_140A714E0, analysis_, ForwardByte())).men[Side()][rank].number;
  }
  uint32_t OpponentByForwardness(uint32_t rank) override {
    return At<pes::touch::Ranking>(Ask<uint64_t>(pes_fn_140A714E0, analysis_, ForwardByte())).men[Side() ^ 1][rank].number;
  }
  Vec3 MovePerTick(uint32_t player) override { return At<Vec3>(AddressOf(MotionOf(player)) + kMotionMove); }
  float FramesUntilAtBall(uint32_t player) override {
    const pes::touch::Ranking& soonest = At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisSoonest);
    return (&soonest.men[0][0])[soonest.place[player] + (player < pes::stop_list::kTeamSize ? 0 : pes::stop_list::kTeamSize)].value;
  }
  bool IsBeyondOffsideLineFor(uint32_t player, float margin) override { return Ask<bool>(pes_fn_140A4C9A0, teams_, player, margin); }
  bool AnotherHasTheCounter() override { return Ask<bool>(pes_fn_14068CB80, teams_, man_); }

  Vec3 TargetPoint(uint32_t player) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A75720, AddressOf(MotionOf(player)))); }
  float PerTickOf(float km_h) override { return Ask<float>(pes_fn_14043C430, km_h); }
  int SideState() override { return Ask<int32_t>(pes_fn_140A62180, teams_, Side(), uint32_t{1}); }
  bool SideHasTactic(int tactic) override { return Ask<bool>(pes_fn_140A63950, teams_, Side(), tactic, uint32_t{0xFF}); }
  int CoachsWordFor(uint32_t number) override { return At<int32_t>(Team() + kCoachsWords + 4 * number); }
  bool ChecksSecondLine() override {
    constexpr uint32_t kCheck = 9;
    const uint64_t side = Ask<uint64_t>(pes_fn_140A489D0, Main(), Side());
    return Ask<bool>(pes_fn_140A64030, man_, kCheck, side, Team());
  }
  int SideCount() override { return Ask<int32_t>(pes_fn_140A50250, teams_, Side(), uint32_t{2}); }
  bool MayBeSentForTheCross() override { return Ask<bool>(pes_fn_1405A5FF0, teams_, man_); }
  float LineOf(int side) override { return float(At<int32_t>(analysis_ + kAnalysisLines + 4 * uint64_t(side))); }
  bool AnotherInCone(uint32_t of, float bearing, float cone_deg, float reach_m) override {
    return Ask<bool>(pes_fn_140A4EAF0, teams_, of, bearing, cone_deg, reach_m, uint8_t{0}, uint8_t{1});
  }
  float TeamFramesUntilAtBall(uint32_t player) override { return Ask<float>(pes_fn_14044E020, Team() + kOwnSoonest, player); }
  uint32_t SideTarget() override { return Ask<uint32_t>(pes_fn_140A63020, teams_, Side()); }
  Near OpponentAtRank(uint32_t rank) override {
    const pes::touch::Ranking& nearest =
        At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisDistances + (int32_t(man_) < int32_t(kPlayers) ? int64_t(int32_t(man_)) * int64_t(pes::touch::kDistancesBytes) : 0));
    const uint32_t number = nearest.men[Side() ^ 1][rank].number;
    if (number >= kPlayers) return {number, 0.0f};
    return {number, (&nearest.men[0][0])[nearest.place[number] + (number < pes::stop_list::kTeamSize ? 0 : pes::stop_list::kTeamSize)].value};
  }
  bool IsOpponentOutfield(uint32_t rank) override {
    return At<int32_t>(pes::touch::TeamOf(s_, Side() ^ 1) + pes::touch::kTeamPlaceKinds + 4 * rank) != pes::touch::kGoalkeeper;
  }
  bool IsPointInCone(uint32_t player, const Vec3& point, float bearing, float cone_deg, float reach_m) override {
    At<Vec3>(Slot(kPointAt)) = point;
    return Ask<bool>(pes_fn_140A53DA0, teams_, player, Slot(kPointAt), bearing, cone_deg, reach_m, 0.0f);
  }
  float OffsideLine(int side) override {
    return At<float>(analysis_ + pes::defence::kAnalysisOffsideLines + pes::defence::kOffsideLineBytes * uint64_t(side) + 4);
  }
  bool CanStillGetIt() override {
    constexpr uint32_t kThree = 3;
    return Ask<bool>(pes_fn_140594A10, teams_, man_, AddressOf(MotionOf(man_)), kThree, -1.0f);
  }
  uint32_t EventsMan() override {
    const uint64_t events = At<uint64_t>(teams_ + pes::touch::kTeamsEvents);
    const uint64_t side = Ask<uint64_t>(pes_fn_140A489D0, Main(), Side());
    const uint64_t named = Ask<uint64_t>(pes_fn_140A3E900, events, Slot(kEventManAt));
    return Ask<uint32_t>(pes_fn_140A62E40, side, At<uint64_t>(named));
  }
  uint32_t FramesLeftOfPass(uint32_t passer) override { return Ask<uint32_t>(pes_fn_140653480, teams_, passer); }
  uint32_t FramesToPlace() override { return Ask<uint32_t>(pes_fn_140655660, teams_, man_, Slot(kPlaceAt), uint32_t{0}, uint8_t{0}); }
  float BearingOfLineWith(uint32_t player) override {
    return At<float>(Ask<uint64_t>(pes_fn_140A71260, analysis_, ForwardByte()) + 4 * uint64_t(player));
  }
  int PositionOf(uint32_t number) override { return At<int32_t>(Team() + pes::defence::kTeamPositions + 4 * number); }
  Vec3 AdjustedPlace() override {
    Ask<void>(pes_fn_140599FF0, Slot(kAdjustedAt), teams_, man_, Slot(kPlaceAt));
    return At<Vec3>(Slot(kAdjustedAt));
  }
  bool IsInTheBallsArcs(float bearing) override { return Ask<bool>(pes_fn_140A72180, analysis_ + kAnalysisArcs, bearing); }
  Vec3 Stepped(const Vec3& from, float heading, float length_m) override {
    At<Vec3>(Slot(kPointAt)) = from;
    At<float>(Slot(kHeadingAt)) = heading;
    Ask<void>(pes_fn_140A8F7C0, Slot(kPointAt), Slot(kHeadingAt), length_m);
    return At<Vec3>(Slot(kPointAt));
  }
  bool CrossSideAllows(uint8_t flag) override { return Ask<bool>(pes_fn_140694EE0, teams_, Side(), flag); }
  int PathPoints(uint32_t player) override { return Ask<uint8_t>(pes_fn_140A6E6B0, AddressOf(MotionOf(player))); }
  Vec3 PathPoint(uint32_t player, uint8_t index) override {
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A76210, AddressOf(MotionOf(player)), index));
  }
  bool CrossesLineAcross(const Vec3& a, const Vec3& b, float x, Vec3& out) override {
    constexpr float kFarOff_m = 1000.0f;
    At<Vec3>(Slot(kPathAAt)) = a;
    At<Vec3>(Slot(kPathBAt)) = b;
    At<Vec3>(Slot(kLineFromAt)) = {x, 0.0f, kFarOff_m};
    At<Vec3>(Slot(kLineToAt)) = {x, 0.0f, -kFarOff_m};
    At<Vec3>(Slot(kCrossingAt)) = {};
    const bool meets = Ask<bool>(pes_fn_140A90D80, Slot(kCrossingAt), Slot(kPathAAt), Slot(kPathBAt), Slot(kLineFromAt), Slot(kLineToAt));
    out = At<Vec3>(Slot(kCrossingAt));
    return meets;
  }
  float TeamSoonest(uint32_t player) override {
    const pes::touch::Ranking& soonest = At<pes::touch::Ranking>(Team() + kOwnSoonest);
    return (&soonest.men[0][0])[soonest.place[player] + (player < pes::stop_list::kTeamSize ? 0 : pes::stop_list::kTeamSize)].value;
  }
  int EventTick() override { return int(LastEvent().tick); }
  int Tick() override { return At<int32_t>(match_ + pes::touch::kMatchTick); }
  uint32_t EventPlayer() override { return Ask<uint32_t>(pes_fn_140A62EA0, teams_, uint64_t(LastEvent().who)); }
  bool IsEngaged(uint32_t player) override {
    const uint64_t side = Ask<uint64_t>(pes_fn_140A489D0, Main(), Side());
    const uint64_t asked = Ask<uint64_t>(pes_fn_141B59E20, Ask<uint64_t>(pes_fn_140A3AF90, side, player));
    return Ask<int32_t>(pes_fn_1408C75C0, asked, uint32_t{2}) > 0 || Ask<int32_t>(pes_fn_1408C75C0, asked, uint32_t{1}) > 0;
  }
  bool OpponentInConeUnflagged(uint32_t of, float bearing, float cone_deg, float reach_m) override {
    return Ask<bool>(pes_fn_140A4E720, teams_, of, bearing, cone_deg, reach_m, uint8_t{0}, uint8_t{0}, 0.0f);
  }
  void AimAhead(float heading, float length_m) override {
    constexpr float kInsideThePitch_m = -2.5f;
    At<float>(Slot(kHeadingAt)) = heading;
    At<Vec3>(Slot(kWayAt)) = {};
    Ask<void>(pes_fn_140A8F7C0, Slot(kWayAt), Slot(kHeadingAt), length_m);
    Ask<void>(pes_fn_140A544D0, Field(), Slot(kWayAt), kInsideThePitch_m, 0.0f);
  }
  float FramesToCutBall(uint32_t opponent, float speed_mps) override {
    At<float>(Slot(kSpeedAt)) = speed_mps;
    return Ask<float>(pes_fn_14069CD40, analysis_ + pes::touch::kAnalysisBall, Slot(kWayAt), AddressOf(MotionOf(man_).at),
                      AddressOf(MotionOf(opponent).at), Slot(kSpeedAt), uint8_t{1});
  }
  bool IsMarkedMan() override { return Ask<bool>(pes_fn_140695110, teams_, man_); }
  float PerTick(float km_h) override { return Ask<float>(pes_fn_1404C8DC0, km_h); }

  bool MayGoForACross() override { return Ask<bool>(pes_fn_1405A8290, teams_, man_, uint8_t{1}); }
  bool IsNamedForTheCross() override { return Ask<bool>(pes_fn_1406940F0, teams_, man_); }
  bool SideIsCrossing() override { return Ask<bool>(pes_fn_140643A30, teams_, Side(), man_); }
  bool CrossIsOpenToHim() override { return Ask<bool>(pes_fn_140642810, teams_, man_); }
  uint8_t MenWantedForTheCross() override { return Ask<uint8_t>(pes_fn_140642D00, teams_, Side()); }
  int CrossRank(uint32_t player) override {
    const uint64_t ranking = Ask<uint64_t>(pes_fn_140A714E0, analysis_, ForwardByte());
    return player < kPlayers ? At<uint8_t>(ranking + kThinksRank + player) : 0;
  }
  bool WaitsOn(uint32_t player, uint32_t* whom) override {
    At<uint32_t>(Slot(kWordAt)) = *whom;
    const bool held = Ask<bool>(pes_fn_1406431E0, teams_, player, Slot(kWordAt), 0);
    *whom = At<uint32_t>(Slot(kWordAt));
    return held;
  }

 private:
  static constexpr uint32_t kPlayers = pes::stop_list::kPlayers;
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  const pes::touch::Event& LastEvent() { return pes::touch::EventBack(s_, teams_, 0); }
  uint64_t PointOf(uint32_t point) {  // where a man stands, or the ball's place (22)
    return point < kPlayers ? AddressOf(MotionOf(point).at) : analysis_ + pes::touch::kAnalysisBall;
  }
  uint64_t Team() { return pes::touch::TeamOf(s_, Side()); }
  uint8_t ForwardByte() { return At<uint8_t>(Team() + pes::touch::kTeamForward); }
  static uint64_t Field() { return At<uint64_t>(Main() + pes::touch::kMainField); }
  const pes::touch::Motion& MotionOf(uint32_t player) { return pes::touch::MotionOf(s_, player); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const uint64_t analysis_, match_;
};

// (the match's AI, the man) -> whether his run is over
template <bool (*Rule)(pes::stop_list::Match&)>
void Run(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  const bool over = Rule(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = over;
}

// The same for a rule that is also told whether a ball to him would be cut off.
template <bool (*Rule)(pes::stop_list::Match&, bool)>
void RunTold(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const bool told = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  const bool over = Rule(match, told);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = over;
}

// The same for a rule that is handed a place and a flag with it.
template <bool (*Rule)(pes::stop_list::Match&, const Vec3&, uint8_t)>
void RunAt(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const Vec3& place = At<Vec3>(s.gpr[R8]);
  const uint8_t flag = uint8_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man);
  const bool over = Rule(match, place, flag);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = over;
}

}  // namespace
PES_REPLACE_ANSWERS(14068B070, Run<pes::stop_list::NextToTheBallOutWide>, 1)
PES_REPLACE_ANSWERS(14068B920, Run<pes::stop_list::BallLevelWithHim>, 1)
PES_REPLACE_ANSWERS(14068D920, Run<pes::stop_list::AnotherIsTheNearerChoice>, 1)
PES_REPLACE_ANSWERS(14068B1A0, Run<pes::stop_list::TeamMateCrowdsHim>, 1)
PES_REPLACE_ANSWERS(140692C50, Run<pes::stop_list::PassGoesAcrossAway>, 1)
PES_REPLACE_ANSWERS(14068E900, Run<pes::stop_list::ManOnTheBallLooksElsewhere>, 1)
PES_REPLACE_ANSWERS(14068EC50, Run<pes::stop_list::OpponentRunsWithHim>, 1)
PES_REPLACE_ANSWERS(14068EFC0, Run<pes::stop_list::StraightBeyondTheBall>, 1)
PES_REPLACE_ANSWERS(140691EF0, Run<pes::stop_list::InTheWayToGoal>, 1)
PES_REPLACE_ANSWERS(140694320, Run<pes::stop_list::CrossNeedsMen>, 1)
PES_REPLACE_ANSWERS(140692FE0, Run<pes::stop_list::WayFromTheBallIsShut>, 1)
PES_REPLACE_ANSWERS(140690B90, Run<pes::stop_list::WideOfABallInTheMiddle>, 1)
PES_REPLACE_ANSWERS(140690630, Run<pes::stop_list::WrongSideForTheCross>, 1)
PES_REPLACE_ANSWERS(140690400, Run<pes::stop_list::PlaceWiderThanTheBall>, 1)
PES_REPLACE_ANSWERS(140690CF0, Run<pes::stop_list::StandingInCover>, 1)
PES_REPLACE_ANSWERS(140694650, Run<pes::stop_list::OpenForTheSquarePass>, 1)
PES_REPLACE_ANSWERS(140693A20, Run<pes::stop_list::CoveredAheadOfTheBall>, 1)
PES_REPLACE_ANSWERS(140693730, RunTold<pes::stop_list::WaitedBehindAShutWay>, 1)
PES_REPLACE_ANSWERS(14068B6E0, Run<pes::stop_list::OutWideWhenTheBallIsReached>, 1)
PES_REPLACE_ANSWERS(14068C680, Run<pes::stop_list::AnotherCounterRunnerHasIt>, 1)
PES_REPLACE_ANSWERS(14068E660, RunTold<pes::stop_list::DribblerSprintsAway>, 1)
PES_REPLACE_ANSWERS(14068B440, RunTold<pes::stop_list::WaitedTooLongShutOff>, 1)
PES_REPLACE_ANSWERS(14068C050, Run<pes::stop_list::TooFarFromTheBall>, 1)
PES_REPLACE_ANSWERS(140693340, Run<pes::stop_list::NoCrossCanReachHim>, 1)
PES_REPLACE_ANSWERS(140692EA0, Run<pes::stop_list::RunningWideOfTheBox>, 1)
PES_REPLACE_ANSWERS(140694BC0, Run<pes::stop_list::TikiTakaCallsHimBack>, 1)
PES_REPLACE_ANSWERS(140691A80, Run<pes::stop_list::SecondLineRunSpent>, 1)
PES_REPLACE_ANSWERS(140691D10, Run<pes::stop_list::SecondLineRunPastTheLine>, 1)
PES_REPLACE_ANSWERS(14068FA10, Run<pes::stop_list::NotNeededForTheCross>, 1)
PES_REPLACE_ANSWERS(14068D0B0, RunTold<pes::stop_list::NoCrossComing>, 1)
PES_REPLACE_ANSWERS(140691300, Run<pes::stop_list::AnotherChanceRunnerHasIt>, 1)
PES_REPLACE_ANSWERS(140690960, Run<pes::stop_list::ChanceRunTooLate>, 1)
PES_REPLACE_ANSWERS(14068AEB0, Run<pes::stop_list::ThereBeforeThePass>, 1)
PES_REPLACE_ANSWERS(140691660, Run<pes::stop_list::AnotherServesAsWell>, 1)
PES_REPLACE_ANSWERS(14068FD90, Run<pes::stop_list::AnotherChanceRunHoldsIt>, 1)
PES_REPLACE_ANSWERS(14068FF00, Run<pes::stop_list::AnotherChanceRunNearer>, 1)
PES_REPLACE_ANSWERS(14068AC40, RunAt<pes::stop_list::PlaceOffTheCross>, 1)
PES_REPLACE_ANSWERS(1406900A0, Run<pes::stop_list::NoAngleToBeFound>, 1)
PES_REPLACE_ANSWERS(140693EF0, Run<pes::stop_list::CoveredOutWide>, 1)
PES_REPLACE_ANSWERS(14068C1A0, Run<pes::stop_list::TeamMateStandsBetween>, 1)
PES_REPLACE_ANSWERS(14068D730, Run<pes::stop_list::InTheBallsChannel>, 1)
PES_REPLACE_ANSWERS(14068FC70, Run<pes::stop_list::PlaceAcrossTheGoal>, 1)
PES_REPLACE_ANSWERS(14068CDE0, Run<pes::stop_list::OverlapTakesTheRoom>, 1)
PES_REPLACE_ANSWERS(14068CC40, Run<pes::stop_list::TooFarBeyondTheBall>, 1)
PES_REPLACE_ANSWERS(14068BAA0, Run<pes::stop_list::AnotherHasJustPlayedIt>, 1)
PES_REPLACE_ANSWERS(1406910C0, Run<pes::stop_list::BackPostRunOver>, 1)
