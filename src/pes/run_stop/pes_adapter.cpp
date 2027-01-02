// Between PES's match and stop.hpp: the run stop rule 0x140688C00. Its records and the pointers it hands on lie where PES lays them on the stack;
// every question of stop.hpp that PES answers with a function of its own is asked of that function.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../touch_memory.hpp"
#include "stop.hpp"

#define PES_FUNCTIONS(X)                                                                                                                        \
  X(140A627E0) X(140A62690) X(140A53F90) X(140A6E340) X(140A401C0) X(141E532E0) X(141E532D0) X(140A580A0) X(140439EF0) X(140439E50)            \
  X(140A92D40) X(1404AB8E0) X(140439FE0) X(1404C8EA0) X(14044E020) X(140599D90) X(1405951B0) X(140A4C9A0) X(140596C30) X(14069CD40)            \
  X(140A4E720) X(1405969B0) X(140A53460) X(1405A7FE0) X(1405A7BE0) X(1405A7D10) X(14068F600) X(14068BD90) X(140596240) X(140692810)            \
  X(140692A00) X(140692580) X(14068A730) X(14068A8C0) X(1405A4B90) X(1405A4F40) X(140694D10) X(14068DBA0) X(14068DE30) X(14068E300)            \
  X(1405A4830) X(1405A40A0) X(1405A1CC0) X(140694320) X(14068EFC0) X(14068E900) X(14068EC50) X(14068D920) X(14068B1A0) X(14068B070)            \
  X(140692C50) X(14068B920) X(140691EF0) X(140692FE0) X(140690B90) X(140690630) X(140690400) X(140690CF0) X(140694650) X(140693A20)            \
  X(140693730) X(14068B6E0) X(14068C680) X(14068E660) X(14068B440) X(14068C050) X(140693340) X(140692EA0) X(140694BC0) X(140691A80)            \
  X(140691D10) X(14068FA10) X(14068D0B0) X(140691300) X(140690960) X(14068AEB0) X(140691660) X(14068FD90) X(14068FF00) X(14068AC40)            \
  X(1406900A0) X(140693EF0) X(14068C1A0) X(14068D730) X(14068FC70) X(14068CDE0) X(14068CC40) X(14068BAA0) X(1406910C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::run_stop::Kick;
using pes::run_stop::Order;
using pes::run_stop::Reason;
using pes::run_stop::Touch;
using pes::run_stop::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Of the match, beside what touch_memory.hpp names.
constexpr uint64_t kMatchRestartStep = 0x11D4;  // 2: the restart step that counts as open play
constexpr int kRestartStepInPlay = 2;
constexpr uint64_t kEventFor = 0x38;  // of the ball's event: side and place of the man it was meant for
constexpr uint64_t kFieldHalfWidth = 0x04, kFieldGoalAreaLine = 0x10;
// Of a team.
constexpr uint64_t kOrderKind = 0x20, kOrderHolds = 0x30, kOrderLocks = 0x37;  // in an order's place (kTeamOrderPlaces)
constexpr uint64_t kTeamRoleOfTheCoach = 0xB748;  // the coach's word for each man
constexpr int kNoWord = 0x30;
// Of a man's think (0x140A489F0).
constexpr uint64_t kAskedMotion = 0x14, kAskedTarget = 0x1C, kThinksPlace = 0x12B0, kPassTarget = 0x1490, kThinkTick = 0x14A8;
constexpr uint64_t kManTarget = 0x5EC;  // of his motion: where it takes him

// PES's frame: what it pushes and its locals, under the return address; and where in it the things it hands to others lie.
constexpr uint64_t kFrame = 0x198, kKeeperAt = 0x4C, kWordAt = 0x50, kSecondPlaceAt = 0xA0, kPlaceAt = 0xB8;

class Asked : public pes::run_stop::Match {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man, int run, uint64_t registry)
      : s_(s), teams_(teams), registry_(registry), man_(man), run_(run), side_(uint32_t(pes::touch::SideOf(man))),
        number_(man < pes::touch::kPlayers ? man % pes::touch::kTeamSize : 0), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)),
        match_(pes::touch::Match()), team_(pes::touch::TeamOf(s, int(side_))) {}

  bool Says(Reason why, uint32_t of, bool with) override {
    switch (why) {
      case Reason::kAboutToPlayHim: return Ask(pes_fn_1405A7FE0, uint8_t{1});
      case Reason::kLongBallToHim: return Ask(pes_fn_1405A7BE0);
      case Reason::kPassGoesToHim: return Ask(pes_fn_1405A7D10, uint8_t{0});
      case Reason::kAtTheGoalAreaLine: return Ask(pes_fn_14068F600);
      case Reason::kAnotherRunsThatDepth: return Ask(pes_fn_14068BD90);
      case Reason::kSupportStillNeeded: return CallFromPesFrame<bool>(s_, pes_fn_140596240, teams_, team_, man_);
      case Reason::kPassWentShortBehindHim: return Ask(pes_fn_140692810);
      case Reason::kPassStopsShortOfHim: return Ask(pes_fn_140692A00);
      case Reason::kLongPassHeIsNotRunningOnTo: return Ask(pes_fn_140692580);
      case Reason::kFreeNearTheBall: return Ask(pes_fn_14068A730, run_, uint8_t(with));
      case Reason::kOpenBeforeGoal: return Ask(pes_fn_14068A8C0, uint8_t(with));
      case Reason::kCrossOnItsWay: return CallFromPesFrame<bool>(s_, pes_fn_1405A4B90, teams_, side_);
      case Reason::kManOnTheBallIsFree: return Ask(pes_fn_1405A4F40, Slot(kPlaceAt));
      case Reason::kRunningBesideTheBall: return Ask(pes_fn_140694D10);
      case Reason::kBallTurnedAwayBehindHim: return Ask(pes_fn_14068DBA0);
      case Reason::kTheyGoDifferentWays: return Ask(pes_fn_14068DE30);
      case Reason::kBallTurnsBack: return Ask(pes_fn_14068E300);
      case Reason::kDownOrHurt: return Ask(pes_fn_140A53460);
      case Reason::kMateCanTakeThePass: return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, teams_, of, uint8_t{0}, uint8_t{1});
      case Reason::kNoWayToHisPlace: return Ask(pes_fn_1405A40A0);
      case Reason::kPassWouldBeCutOut: return Ask(pes_fn_1405A1CC0);
      case Reason::kCrossNeedsMen: return Ask(pes_fn_140694320);
      case Reason::kStraightBeyondTheBall: return Ask(pes_fn_14068EFC0);
      case Reason::kManOnTheBallLooksElsewhere: return Ask(pes_fn_14068E900);
      case Reason::kOpponentRunsWithHim: return Ask(pes_fn_14068EC50);
      case Reason::kAnotherIsTheNearerChoice: return Ask(pes_fn_14068D920);
      case Reason::kTeamMateCrowdsHim: return Ask(pes_fn_14068B1A0);
      case Reason::kNextToTheBallOutWide: return Ask(pes_fn_14068B070);
      case Reason::kPassGoesAcrossAway: return Ask(pes_fn_140692C50);
      case Reason::kBallLevelWithHim: return Ask(pes_fn_14068B920);
      case Reason::kInTheWayToGoal: return Ask(pes_fn_140691EF0);
      case Reason::kWayFromTheBallIsShut: return Ask(pes_fn_140692FE0);
      case Reason::kWideOfABallInTheMiddle: return Ask(pes_fn_140690B90);
      case Reason::kWrongSideForTheCross: return Ask(pes_fn_140690630);
      case Reason::kPlaceWiderThanTheBall: return Ask(pes_fn_140690400);
      case Reason::kStandingInCover: return Ask(pes_fn_140690CF0);
      case Reason::kOpenForTheSquarePass: return Ask(pes_fn_140694650);
      case Reason::kCoveredAheadOfTheBall: return Ask(pes_fn_140693A20);
      case Reason::kWaitedBehindAShutWay: return Ask(pes_fn_140693730, uint8_t(with));
      case Reason::kOutWideWhenTheBallIsReached: return Ask(pes_fn_14068B6E0);
      case Reason::kAnotherCounterRunnerHasIt: return Ask(pes_fn_14068C680);
      case Reason::kDribblerSprintsAway: return Ask(pes_fn_14068E660, uint8_t(with));
      case Reason::kWaitedTooLongShutOff: return Ask(pes_fn_14068B440, uint8_t(with));
      case Reason::kTooFarFromTheBall: return Ask(pes_fn_14068C050, registry_);
      case Reason::kNoCrossCanReachHim: return Ask(pes_fn_140693340);
      case Reason::kRunningWideOfTheBox: return Ask(pes_fn_140692EA0);
      case Reason::kTikiTakaCallsHimBack: return Ask(pes_fn_140694BC0);
      case Reason::kSecondLineRunSpent: return Ask(pes_fn_140691A80);
      case Reason::kSecondLineRunPastTheLine: return Ask(pes_fn_140691D10);
      case Reason::kNotNeededForTheCross: return Ask(pes_fn_14068FA10);
      case Reason::kNoCrossComing: return Ask(pes_fn_14068D0B0, uint8_t(with));
      case Reason::kAnotherChanceRunnerHasIt: return Ask(pes_fn_140691300);
      case Reason::kChanceRunTooLate: return Ask(pes_fn_140690960);
      case Reason::kThereBeforeThePass: return Ask(pes_fn_14068AEB0);
      case Reason::kAnotherServesAsWell: return Ask(pes_fn_140691660);
      case Reason::kAnotherChanceRunHoldsIt: return Ask(pes_fn_14068FD90);
      case Reason::kAnotherChanceRunNearer: return Ask(pes_fn_14068FF00);
      case Reason::kPlaceOffTheCross:
        CallFromPesFrame(s_, pes_fn_140596C30, Slot(kSecondPlaceAt), teams_, man_);
        return Ask(pes_fn_14068AC40, Slot(kSecondPlaceAt), uint8_t{0});
      case Reason::kNoAngleToBeFound: return Ask(pes_fn_1406900A0);
      case Reason::kCoveredOutWide: return Ask(pes_fn_140693EF0);
      case Reason::kTeamMateStandsBetween: return Ask(pes_fn_14068C1A0);
      case Reason::kInTheBallsChannel: return Ask(pes_fn_14068D730);
      case Reason::kPlaceAcrossTheGoal: return Ask(pes_fn_14068FC70);
      case Reason::kOverlapTakesTheRoom: return Ask(pes_fn_14068CDE0);
      case Reason::kTooFarBeyondTheBall: return Ask(pes_fn_14068CC40);
      case Reason::kAnotherHasJustPlayedIt: return Ask(pes_fn_14068BAA0);
      case Reason::kBackPostRunOver: return Ask(pes_fn_1406910C0);
    }
    return false;
  }

  int TheRun() const override { return run_; }
  uint32_t Man() const override { return man_; }
  bool IsOpenPlay() const override {
    return At<int32_t>(match_ + pes::touch::kMatchPlay) == pes::touch::kGoesOn || At<int32_t>(match_ + kMatchRestartStep) == kRestartStepInPlay;
  }
  bool HisSideHasTheBall() const override { return At<uint8_t>(team_ + pes::touch::kTeamHasTheBall) != 0; }
  float Forward() const override { return At<int8_t>(team_ + pes::touch::kTeamForward); }
  float TeamHeading() const override { return At<float>(team_ + pes::touch::kTeamHeading); }
  bool HasTheCoachsWord() const override { return CoachsWord() != kNoWord; }
  int CoachsWord() const override { return At<int32_t>(team_ + kTeamRoleOfTheCoach + 4 * number_); }
  Order HisOrder() const override {
    const uint64_t at = team_ + pes::defence::kTeamOrderPlaces + pes::defence::kOrderPlaceBytes * number_;
    return {At<int32_t>(at + kOrderKind), At<uint8_t>(at + kOrderHolds) != 0, At<uint8_t>(at + kOrderLocks) != 0};
  }
  int Doing() const override { return MotionOf(man_).order; }
  int ThinkState() const override { return CallFromPesFrame<int32_t>(s_, pes_fn_140A580A0, Think(man_)); }
  bool BodySaysGoOn() const override { return Body(man_).flags >> 21 & 1; }
  int RunAge() const override {
    const uint64_t entry = CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0,
                                                  team_ + pes::runs::kTeamHistory + pes::runs::kHistoryBytes * number_, 0);
    return int(At<uint32_t>(entry + pes::runs::kHistoryNow) - At<uint32_t>(entry + pes::runs::kHistorySince));
  }

  uint32_t ManOnTheBall() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  uint32_t PassedTo() const override { return At<uint32_t>(analysis_ + pes::touch::kAnalysisPassedTo); }
  uint32_t SidesManOnTheBall() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, teams_, side_); }
  uint32_t Keeper() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A62690, teams_, side_); }
  bool KeeperHoldsIt(uint32_t keeper) override {
    At<uint32_t>(Slot(kKeeperAt)) = keeper;
    return CallFromPesFrame<int8_t>(s_, pes_fn_140A53F90, teams_, Slot(kKeeperAt)) > 0;
  }
  bool IsOnThePitch(uint32_t player) const override { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) != 0); }
  bool IsAnOutfielder(uint32_t player) const override {
    const uint64_t team = pes::touch::TeamOf(s_, pes::touch::SideOf(player));
    return At<int32_t>(team + pes::touch::kTeamPlaceKinds + 4 * (player % pes::touch::kTeamSize)) != pes::touch::kGoalkeeper;
  }
  Kick KickOf(uint32_t player) const override {
    const pes::touch::Doing& body = Body(player);
    return {body.action, body.frame, body.contact_frame};
  }
  bool IsAKick(int motion) const override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E340, motion); }
  uint32_t PassTargetOf(uint32_t player) const override { return At<uint32_t>(Think(player) + kPassTarget); }
  int AskedMotion(uint32_t player) const override { return At<int32_t>(Think(player) + kAskedMotion); }
  uint32_t AskedTarget(uint32_t player) const override { return At<uint32_t>(Think(player) + kAskedTarget); }
  int ThinkTick() const override { return At<int32_t>(Think(man_) + kThinkTick); }
  Touch LastTouch() const override {
    const pes::touch::Event& event = Last();
    return {event.kind, event.unknown_40, Now() - int(event.tick)};
  }
  uint32_t TouchBy() override { return pes::touch::PlayerOf(s_, teams_, Last()); }
  uint32_t TouchFor() override {
    return CallFromPesFrame<uint32_t>(s_, pes_fn_140A62EA0, teams_, At<uint64_t>(AddressOf(Last()) + kEventFor));
  }
  int Now() const override { return At<int32_t>(match_ + pes::touch::kMatchTick); }

  Vec3 Position(uint32_t player) const override { return MotionOf(player).at; }
  float Facing(uint32_t player) const override { return MotionOf(player).facing; }
  Vec3 ThinkPlace() const override { return At<Vec3>(Think(man_) + kThinksPlace); }
  Vec3 Ball() const override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }

  float GoalAreaLine() const override { return Field(kFieldGoalAreaLine); }
  float HalfLength() const override { return Field(pes::defence::kFieldHalfLength); }
  float HalfWidth() const override { return Field(kFieldHalfWidth); }
  float LineOfHisSide() override { return CallFromPesFrame<float>(s_, pes_fn_140599D90, teams_, side_); }
  bool IsBeyondTheLine(float margin) override { return Ask(pes_fn_1405951B0, margin); }
  bool IsBeyondOffsideLine(float margin) override { return Ask(pes_fn_140A4C9A0, margin); }

  int Fps() override { return CallFromPesFrame<int>(s_, pes_fn_141E532E0); }
  float FpsAsFloat() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }

  float Bearing(const Vec3& from, const Vec3& to) override { return CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to)); }
  float BearingInTurn(const Vec3& from, const Vec3& to) override {
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, Slot(kWordAt), AddressOf(from), AddressOf(to)));
  }
  float Atan2(float along_x, float along_z) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, along_x, along_z); }
  float KickBearing(uint32_t player) override {
    const uint64_t body = AddressOf(MotionOf(player));
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_1404AB8E0, body, Slot(kWordAt)));
  }
  float BearingBetween(uint32_t from, uint32_t to) const override { return CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, from, to); }
  float DistanceSquaredBetween(uint32_t a, uint32_t b) const override { return CallFromPesFrame<float>(s_, pes_fn_1404C8EA0, analysis_, a, b); }
  float FramesUntilAtBall(uint32_t player) const override {
    return CallFromPesFrame<float>(s_, pes_fn_14044E020, analysis_ + pes::touch::kAnalysisSoonest, player);
  }

  void FindPlace() override { CallFromPesFrame(s_, pes_fn_140596C30, Slot(kPlaceAt), teams_, man_); }
  Vec3 Place() const override { return At<Vec3>(Slot(kPlaceAt)); }
  float FramesToCutOut(uint32_t opponent, float ball_mps) override {
    At<float>(Slot(kWordAt)) = ball_mps;
    return CallFromPesFrame<float>(s_, pes_fn_14069CD40, analysis_ + pes::touch::kAnalysisBall, Slot(kPlaceAt), AddressOf(MotionOf(man_).at),
                                   AddressOf(MotionOf(opponent).at), Slot(kWordAt), uint8_t{1});
  }
  bool OpponentInCone(uint32_t of, float bearing, float cone_deg, float reach_m, bool held) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, teams_, of, bearing, cone_deg, reach_m, uint8_t(held), uint8_t{1}, 0.0f);
  }

 private:
  template <typename... More>
  bool Ask(void (*rule)(PesState&), More... more) {
    return CallFromPesFrame<bool>(s_, rule, teams_, man_, more...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  const pes::touch::Motion& MotionOf(uint32_t player) const { return pes::touch::MotionOf(s_, player); }
  const pes::touch::Doing& Body(uint32_t player) const { return pes::touch::DoingOf(s_, player); }
  uint64_t Think(uint32_t player) const { return pes::touch::InfoOf(s_, player); }
  const pes::touch::Event& Last() const { return pes::touch::EventBack(s_, teams_, 0); }
  static float Field(uint64_t what) { return At<float>(At<uint64_t>(Main() + pes::touch::kMainField) + what); }

  PesState& s_;
  const uint64_t teams_, registry_;
  const uint32_t man_;
  const int run_;
  const uint32_t side_, number_;
  const uint64_t analysis_, match_, team_;
};

// (the match's AI, the man, his run's action, the registry of the runs) -> whether his run is over
void Stops(PesState& s) {
  const uint64_t teams = s.gpr[RCX], registry = s.gpr[R9], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int run = int(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, teams, man, run, registry);
  const bool over = pes::run_stop::Stops(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = over;
}

}  // namespace
PES_REPLACE_ANSWERS(140688C00, Stops, 1)
