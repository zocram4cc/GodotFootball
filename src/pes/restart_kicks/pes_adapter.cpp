// Between PES's match and the restart kicks' rules. Each function gets what 0x142135C50 has: (PES's object of the thought, room for the
// answer, what he knows).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "corner.hpp"
#include "free_kick.hpp"
#include "goal_kick.hpp"
#include "kick_off.hpp"
#include "penalty.hpp"
#include "throw_in.hpp"

#define PES_FUNCTIONS(X) \
  X(140439E50) \
  X(140479470) \
  X(140481B00) \
  X(1404C8E60) \
  X(1404F6110) \
  X(140507740) \
  X(14061E7C0) \
  X(14063D8A0) \
  X(14063E960) \
  X(1406997E0) \
  X(140A3BFC0) \
  X(140A3E940) \
  X(140A40BD0) \
  X(140A43040) \
  X(140A43060) \
  X(140A48910) \
  X(140A489F0) \
  X(140A48A10) \
  X(140A48A30) \
  X(140A57800) \
  X(140A604D0) \
  X(140A62690) \
  X(140A638C0) \
  X(140A63940) \
  X(140A6E470) \
  X(140A71220) \
  X(140A71460) \
  X(140A84F20) \
  X(140A8F890) \
  X(141E532D0) \
  X(141E532E0) \
  X(141E5D4C0) \
  X(141F9C3B0) \
  X(142118C90) \
  X(142118D20) \
  X(142119D20) \
  X(142119D80) \
  X(142119D90) \
  X(142119DB0) \
  X(142119DD0) \
  X(142132660) \
  X(142134A40) \
  X(142134C20) \
  X(142134FE0) \
  X(142135230) \
  X(142135430) \
  X(142135700) \
  X(1423E7FD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::restart_kicks;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// The thought's object.
constexpr uint64_t kThoughtWaited = 0x40, kThoughtStepBegan = 0x44, kThoughtStep = 0x48, kThoughtCount = 0x4C;
// PES's main object and the match.
constexpr uint64_t kMainFlow = 0x3B0, kMainSetPieces = 0x360, kMainPads = 0x180, kMainCaller = 0x400;
constexpr uint64_t kMatchFrame = 0x1198, kMatchRestartFrame = 0x11A4, kMatchSecondStep = 0x11C5, kMatchSecondKick = 0x11C6;
constexpr uint64_t kMatchTwoMen = 0x1480, kMatchAtOne = 0x14C4, kMatchKickOffMode = 0x14C8, kMatch14B8 = 0x14B8, kMatch1588 = 0x1588;
constexpr uint64_t kMatchTaker = 0x173C, kMatchSecondTaker = 0x1740, kMatchOnPitch = 0x1748, kMatchRestartState = 0x1775;
// Who is there: the teams' object, the match analysis, the view.
constexpr uint64_t kAnalysisHeading = 0x247D4, kAnalysisSideList = 0x2470C, kAnalysisOfAMan = 0x22E4C;
constexpr uint64_t kMotionSpeed = 0x574, kMotionState = 0x5D0, kPassDanger = 0xEC, kPassPath = 0xE0;

// PES's list of mates or opponents around a man, nearest first (INF): two sides of eleven.
struct Listed {
  int32_t man;
  float distance_squared;
};
// What the analysis keeps for each man: both sides' lists, how many each holds, and where a man stands in them.
struct Around {
  Listed list[2][kTeamSize];
  uint8_t count[2], place[kPlayers];
};
static_assert(sizeof(Around) == 200);

// What the kicks share: the thought, the answer and the questions they ask PES. `depth` is how far PES's function stands below its
// caller's stack; what it calls runs there, and its own locals lie there.
class Taker {
 public:
  explicit Taker(PesState& s, uint64_t depth)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - depth), thought_(s.gpr[RCX]), answer_at_(s.gpr[RDX]), t_at_(s.gpr[R8]),
        t_(At<Thought>(t_at_)), he_(*t_.he), answer_(At<Answer>(answer_at_)), match_(At<uint64_t>(Main() + kMainMatch)) {
    s_.gpr[RSP] = frame_;
  }
  ~Taker() { s_.gpr[RSP] = entry_; }

  uint32_t Player() const { return uint32_t(he_.player); }
  uint32_t Waited() const { return At<uint32_t>(thought_ + kThoughtWaited); }
  uint32_t TicksPerSecond() { return Ask<uint32_t>(pes_fn_141E532E0); }
  float TicksPerSecondF() { return Ask<float>(pes_fn_141E532D0); }
  uint32_t Mate(int k) const { return uint32_t(he_.side * kTeamSize + k); }
  bool IsOnThePitch(uint32_t man) const { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0); }
  bool CanReach(uint32_t number_in_the_team) { return Ask<uint32_t>(pes_fn_142118D20, Passes(), number_in_the_team) == kTeamSize; }
  bool BuildsUpShort() const { return he_.build_up == 1; }
  bool IsCalled() {
    const uint64_t caller = At<uint64_t>(Main() + kMainCaller);
    return caller && Ask<bool>(pes_fn_141F9C3B0, caller);
  }

  void ResetAnswer() { Do(pes_fn_142119D20, answer_at_); }
  void AnswerAct(Act act) { answer_.act = act; }
  // An act with its receiver's part laid out afresh.
  void Start(Act act) {
    answer_.act = act;
    Do(pes_fn_142119DB0, answer_at_ + 8);
  }
  void AnswerReceiver(int man) { answer_.receiver = man; }
  void AnswerPass(uint32_t man, PassHow how) {
    Start(kPassTo);
    answer_.how = how;
    answer_.receiver = int(man);
  }
  void AnswerThrowTo(uint32_t man) {  // the height left as it was
    Start(kPassTo);
    answer_.receiver = int(man);
  }

 protected:
  uint64_t Passes() const { return t_.view + kViewPasses; }
  uint64_t Analysis() const { return At<uint64_t>(t_.teams + kTeamsAnalysis); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t entry_, frame_, thought_, answer_at_, t_at_;
  const Thought& t_;
  const Himself& he_;
  Answer& answer_;
  const uint64_t match_;
};

// The list 0x140507740 gives for him, and what reads it.
class MateLists : public Taker {
 public:
  using Taker::Taker;
  void ListTheMates() { list_ = Ask<uint64_t>(pes_fn_140507740, Analysis(), Player()); }
  uint32_t NearMate(int k) const { return uint32_t(Entry(k).man); }

 protected:
  const Listed& Entry(int k) const { return At<Around>(list_).list[Side()][k]; }
  int Side() const { return he_.player >= kTeamSize && he_.player < kPlayers; }
  uint64_t list_ = 0;
};

class KickOffTaker : public Taker {
 public:
  explicit KickOffTaker(PesState& s) : Taker(s, 0x58) {}

  bool IsTheMatchHoldingIt() { return Ask<bool>(pes_fn_1423E7FD0, At<uint64_t>(Main() + kMainFlow)); }
  bool PlaysItAway() {
    if (Ask<uint8_t>(pes_fn_140A3BFC0, match_, uint32_t(he_.side)) == 1) return true;
    const uint8_t state = At<uint8_t>(match_ + kMatchRestartState);
    return state == 8 || state == 10;
  }
  void AnswerTurnAway() {
    answer_.act = kTurnAway;
    Do(pes_fn_142119D80, answer_at_ + 8);
    answer_.receiver = 4;
    float degrees = At<float>(Analysis() + kAnalysisHeading + int64_t(he_.player) * 4) + 180.f;
    if (0.f > degrees)
      degrees += 360.f;
    else if (!(degrees < 360.f))
      degrees += -360.f;
    At<float>(answer_at_ + 0xC) = degrees;
  }
  bool IsThePassLeftOpen() const { return At<int32_t>(match_ + kMatchKickOffMode + int64_t(he_.side) * 4) == 0; }
  void AnswerPassToNobodyYet() {
    Start(kPassTo);
    answer_.how = kFeet;
  }
  // The spot, on PES's stack, where the distance asks for it.
  void PutTheSpot() {
    At<float>(frame_ + 0x20) = float(direction_) * kNumbers.back_from_the_spot;
    At<uint64_t>(frame_ + 0x24) = 0;
  }
  float FromTheSpot(uint32_t man) {
    const uint64_t motion = Motion(man);
    return Ask<float>(pes_fn_140A8F890, motion + kMotionPosition, frame_ + 0x20);
  }
  // The side's object 0x140A48A30 gives: its byte +0x254 is the direction it plays.
  void LookUpHisSide() { direction_ = At<int8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(he_.side)) + 0x254); }

 private:
  int8_t direction_ = 0;
};

class GoalKickTaker : public Taker {
 public:
  explicit GoalKickTaker(PesState& s) : Taker(s, 0x28) {}

  bool IsTheComputers() {
    const uint64_t pad = Ask<uint64_t>(pes_fn_140A48910, Main(), Player());
    return Ask<bool>(pes_fn_140A6E470, uint64_t(int64_t(At<int8_t>(pad + 1))));
  }
  int Step() const { return At<int32_t>(thought_ + kThoughtStep); }
  void GoTo(GoalKickStep step) { At<int32_t>(thought_ + kThoughtStep) = step; }
  uint32_t StepBegan() const { return At<uint32_t>(thought_ + kThoughtStepBegan); }
  void BeginStepNow() { At<uint32_t>(thought_ + kThoughtStepBegan) = Waited(); }
  bool HasAMateOnThePitch() const {
    for (int k = 0; k < kTeamSize; ++k) {
      const uint64_t man = uint64_t(int64_t(he_.side) * kTeamSize + k);
      if (man != uint64_t(int64_t(he_.player)) && man <= 21 && IsOnThePitch(uint32_t(man))) return true;
    }
    return false;
  }
  uint32_t FirstChoice() { return Ask<uint32_t>(pes_fn_142132660, t_at_, 0); }
  uint32_t SecondChoice() { return Ask<uint32_t>(pes_fn_142135230, thought_, t_at_); }
  bool IsTheMatchAtOne() const { return At<int32_t>(match_ + kMatchAtOne) == 1; }
  bool IsUnhurried() const { return kNumbers.unhurried_below > At<float>(AddressOf(*t_.senses) + 0x18); }
  void AnswerLongTo(uint32_t man) {
    Start(kPassTo);
    answer_.receiver = int(man);
    answer_.unknown_11 = 1;
    answer_.how = kLofted;
  }
};

class PenaltyTaker : public Taker {
 public:
  explicit PenaltyTaker(PesState& s) : Taker(s, 0x38) {}

  bool IsTheMatchHoldingIt() { return Ask<bool>(pes_fn_1423E7FD0, At<uint64_t>(Main() + kMainFlow)); }
  bool HoldsForTheFirstReason() { return Ask<bool>(pes_fn_140A43040, At<uint64_t>(Main() + kMainFlow)); }
  bool HoldsForTheSecondReason() { return Ask<bool>(pes_fn_140A43060, At<uint64_t>(Main() + kMainFlow)); }
  void ShootThePenalty() {
    answer_.act = kShot;
    Do(pes_fn_142119DD0, answer_at_ + 8);
    const uint64_t aim = Ask<uint64_t>(pes_fn_142134A40, thought_, frame_ + 0x20, t_at_);
    At<uint32_t>(answer_at_ + 0xC) = At<uint32_t>(aim);
    At<uint32_t>(answer_at_ + 0x14) = At<uint32_t>(aim + 4);
    At<uint32_t>(answer_at_ + 0x10) = At<uint32_t>(aim + 8);
  }
};

class ThrowInTaker : public MateLists {
 public:
  explicit ThrowInTaker(PesState& s) : MateLists(s, 0x78) {}

  // PES turns a point straight across from him (0x140439E50); nothing reads the answer.
  void LookFromTheTouchline() {
    const uint64_t position = Motion(Player()) + kMotionPosition;
    At<uint64_t>(frame_ + 0x24) = 0;
    At<float>(frame_ + 0x20) = At<float>(position);
    Do(pes_fn_140439E50, frame_ + 0x80, position, frame_ + 0x20);
  }
  bool HasTheLongThrow() { return Ask<bool>(pes_fn_14063E960, t_.teams, Player(), 19); }
  uint32_t FirstChoice() { return Ask<uint32_t>(pes_fn_142135700, thought_, t_at_); }
  uint32_t AnotherChoice() { return Ask<uint32_t>(pes_fn_142135430, thought_, t_at_); }
  bool IsTakenUp(uint32_t mate) { return Ask<bool>(pes_fn_140A638C0, t_.teams, mate); }
  void AnswerThrow(Act act, int k) {
    Start(act);
    answer_.receiver = Entry(k).man;
  }
  void AnswerThrowToNobody() { Start(kPassTo); }
};

class CornerTaker : public Taker {
 public:
  explicit CornerTaker(PesState& s) : Taker(s, 0xB8) {}

  void LookUpHisMotion() { Do(pes_fn_140A489F0, Main(), Player()); }  // answer unused
  uint32_t TickOfTheCorner() {
    return At<uint32_t>(Ask<uint64_t>(pes_fn_140A3E940, At<uint64_t>(t_.teams + kTeamsBallEvents), 0) + 8);
  }
  bool HasAMateComingShort() {
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t man = Mate(k);
      if (man <= 21 && IsOnThePitch(man) && man != Player() && At<int32_t>(Motion(man) + kMotionState) == kNumbers.coming_short_motion) return true;
    }
    return false;
  }
  uint32_t ShortMate() {
    list_ = Analysis() + kAnalysisSideList;
    if (he_.side < 2) list_ += 8 + int64_t(he_.side) * int64_t(sizeof(Listed) * kTeamSize);
    return At<uint32_t>(list_);
  }
  float ShortMateDistanceSquared() const { return At<float>(list_ + 4); }
  void AnswerCallShort() { answer_.act = kCallShort; }
  int PassRating(uint32_t mate) {
    pass_ = Ask<uint64_t>(pes_fn_142118C90, Passes(), mate <= 21 ? mate % kTeamSize : 0);
    return At<int32_t>(pass_);
  }
  // Whether the other side has anyone in his list of the taker's record.
  bool HasAnOpponentNear(uint32_t) {
    record_ = Analysis() + kAnalysisOfAMan + (At<int32_t>(list_) < kPlayers ? int64_t(At<int32_t>(list_)) * int64_t(sizeof(Around)) : 0);
    return At<Around>(record_).count[Other()] > 0;
  }
  float PassDanger() const { return At<float>(pass_ + kPassDanger); }
  float NearestOpponentSquared(uint32_t) const { return At<Around>(record_).list[Other()][0].distance_squared; }
  void AnswerPassToTheShortMate() {
    Start(kPassTo);
    answer_.how = kFeet;
    answer_.receiver = At<int32_t>(list_);
  }
  uint32_t CrossChoice() { return Ask<uint32_t>(pes_fn_142134C20, thought_, t_at_); }
  void AnswerCross(uint32_t man) {
    Start(kPassTo);
    answer_.receiver = int(man);
    answer_.how = kLofted;
  }
  int BallCode() { return int(At<uint64_t>(Ask<uint64_t>(pes_fn_140A84F20, Player())) >> 32); }
  int ListedMate(uint32_t k) const {
    const Around& mine = Record(he_.player);
    return he_.side >= 0 && he_.side < 2 ? mine.list[he_.side][k].man : mine.list[0][0].man;
  }
  float ListedDistance(int man) const {
    const Around& mine = Record(he_.player);
    const int first = man < 0 || man < kTeamSize ? 0 : kTeamSize;
    return std::sqrt((&mine.list[0][0])[first + At<uint8_t>(AddressOf(mine.place) + int64_t(man))].distance_squared);
  }
  void AnswerCrossUnchosen() {
    Start(kPassTo);
    answer_.how = kLofted;
  }

 private:
  const Around& Record(int player) const {
    return At<Around>(Analysis() + kAnalysisOfAMan + (player < kPlayers ? int64_t(player) * int64_t(sizeof(Around)) : 0));
  }
  int Other() const { return uint32_t(he_.side) <= 1 ? he_.side == 0 : 0; }
  uint64_t list_ = 0, pass_ = 0, record_ = 0;
};

class FreeKickTaker : public MateLists {
 public:
  explicit FreeKickTaker(PesState& s) : MateLists(s, 0x1A8) {}

  // What PES reads before it asks anything else.
  void LookUpTheTaker() {
    ranges_ = Ask<uint64_t>(pes_fn_141E5D4C0, t_.unknown_10, 37);
    set_pieces_ = At<uint64_t>(Main() + kMainSetPieces);
    ball_ = At<uint64_t>(Main() + kMainBall);
    field_ = At<uint64_t>(Main() + kMainField);
    pads_ = At<uint64_t>(Main() + kMainPads);
    side_object_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(Side()));
    Do(pes_fn_140A489F0, Main(), Player());  // answer unused
    pad_ = Ask<uint64_t>(pes_fn_140A48910, Main(), Player());
    goal_measure_ = Ask<float>(pes_fn_140A71460, Analysis(), uint32_t(Forward()));
  }
  uint32_t Thoughts() const { return At<uint32_t>(thought_ + kThoughtCount); }
  void FindWhoIsSteered() {
    two_man_ = uint32_t(At<int32_t>(match_ + kMatchTwoMen) - 1) <= 2;
    if (two_man_ && !At<uint8_t>(match_ + kMatchSecondStep) && !At<uint8_t>(match_ + kMatchSecondKick))
      steered_pair_ = Ask<bool>(pes_fn_140479470, pads_, At<uint32_t>(match_ + kMatchTaker)) ||
                      Ask<bool>(pes_fn_140479470, pads_, At<uint32_t>(match_ + kMatchSecondTaker));
  }
  bool MayShoot() {
    return !Ask<bool>(pes_fn_140A63940, At<uint32_t>(match_ + kMatch1588)) && Ask<uint8_t>(pes_fn_1406997E0, t_.view + kViewGoal) == 1 &&
           At<uint8_t>(AddressOf(*t_.senses) + 0x71) == 0;
  }
  // The ball in the box of the block 37's +8 and +0xC before the other side's goal.
  bool IsBallInFrontOfTheGoal() {
    const float deep = At<float>(ranges_ + 0xC) * kNumbers.half, wide = (At<float>(ranges_ + 8) + At<float>(ranges_ + 8)) * kNumbers.half;
    const float centre = (At<float>(field_) - deep) * he_.forward;
    const uint64_t p = Ask<uint64_t>(pes_fn_140A57800, ball_);
    in_the_box_ = false;
    if (At<float>(p) > centre - deep && centre + deep > At<float>(p)) {
      const float z = At<float>(p + 8);
      in_the_box_ = z > 0.f - wide && wide + 0.f > z;
    }
    return in_the_box_;
  }
  float GoalMeasure() const { return goal_measure_; }
  bool IsALongShooter() {
    const uint64_t got = Ask<uint64_t>(pes_fn_140A40BD0, side_object_, frame_ + 0x80);
    if (Ask<bool>(pes_fn_140A604D0, got, 31)) return false;
    if (!Ask<bool>(pes_fn_14063E960, t_.teams, Player(), kNumbers.skill_long_range)) return false;
    return At<uint8_t>(set_pieces_ + 4) < kNumbers.long_range_power_below;
  }
  void KeepLongShot(bool v) { long_shot_ = v; }
  bool LongShot() const { return long_shot_; }
  bool IsADeadBallMan() {
    if (Ask<bool>(pes_fn_14063E960, t_.teams, Player(), kNumbers.skill_free_kick)) return true;
    if (Ask<uint8_t>(pes_fn_14063D8A0, t_.teams, Player(), kNumbers.attribute_a) >= kNumbers.attribute_a_from) return true;
    return Ask<uint8_t>(pes_fn_14063D8A0, t_.teams, Player(), kNumbers.attribute_b) >= kNumbers.attribute_b_from;
  }
  void KeepDeadBallMan(bool v) { dead_ball_man_ = v; }
  float Reach(uint64_t length) const { return At<float>(ranges_ + length) * At<float>(ranges_ + length); }
  bool IsTheTwoManKick() const { return two_man_; }
  bool IsSteeredPair() const { return steered_pair_; }
  bool IsTouchedFirst() {
    if (Ask<bool>(pes_fn_140A6E470, uint64_t(int64_t(At<int8_t>(pad_ + 1))))) return false;
    if (At<uint8_t>(match_ + kMatchSecondStep) || At<uint8_t>(match_ + kMatchSecondKick)) return false;
    return (At<uint32_t>(match_ + kMatchFrame) - At<uint32_t>(match_ + kMatchRestartFrame)) % 100 < kNumbers.touch_in_100;
  }
  void AnswerTouch() {
    answer_.act = kTouchForTheSecond;
    Do(pes_fn_142119D90, answer_at_ + 8);
    answer_.receiver = 12;
  }
  float AimHeight() const { return (At<float>(field_ + 0xC) + At<float>(field_ + 0xC)) / kNumbers.aim_height_of; }
  float AimDepth() const { return he_.forward * At<float>(field_); }
  float GoalWidth() const { return At<float>(field_ + 8); }
  uint32_t MarkedOut() { return Ask<uint32_t>(pes_fn_140A62690, t_.teams, uint32_t(Side() < 2 ? Side() ^ 1 : 0)); }
  float SideOfTheOther(uint32_t man) { return At<float>(Motion(man) + kMotionPosition + 8); }
  void AnswerShot(float depth, float height, float across, bool from_afar) {
    answer_.act = kShot;
    Do(pes_fn_142119DD0, answer_at_ + 8);
    At<float>(answer_at_ + 0xC) = depth;
    At<float>(answer_at_ + 0x14) = height;
    At<float>(answer_at_ + 0x10) = across;
    answer_.receiver = from_afar ? 4 : dead_ball_man_ ? 3 : 1;  // the kind of kick
  }

  bool IsTheBallOutWide() {
    const uint64_t senses = AddressOf(*t_.senses);
    if (!(std::fabs(At<float>(senses + 0x48)) > At<float>(field_ + 0x1C) - kNumbers.cross_if_ball_beyond_m)) return false;
    return At<float>(senses + 0x40) * he_.forward > At<float>(field_) * kNumbers.half;
  }
  // PES calls it with the match in rsi, and 0x142134FE0 stores the rsi it finds (an exchange with a slot at 0x15B928CA8).
  uint32_t CrossOfTheWing() {
    enum { RSI = 6 };
    const uint64_t kept = s_.gpr[RSI];
    s_.gpr[RSI] = match_;
    const uint32_t mate = Ask<uint32_t>(pes_fn_142134FE0, thought_, t_at_);
    s_.gpr[RSI] = kept;
    return mate;
  }
  float MatchValue14B8() const { return At<float>(match_ + kMatch14B8); }
  int PassRating(uint32_t mate) {
    pass_ = Ask<uint64_t>(pes_fn_142118C90, Passes(), mate % kTeamSize);
    return At<int32_t>(pass_);
  }
  float NearestOpponentSquared(uint32_t man) { return Ask<float>(pes_fn_1404C8E60, Analysis(), man); }
  float AheadMeasure(uint32_t man) { return Ask<float>(pes_fn_14061E7C0, Analysis(), uint32_t(Forward()), man); }
  uint32_t OpponentNearest(uint32_t mate) {
    const int other = Side() < 2 ? Side() ^ 1 : 0;
    const Around& his = At<Around>(Analysis() + kAnalysisOfAMan + uint64_t(mate) * sizeof(Around));
    return uint32_t((other < 2 ? his.list[other] : his.list[0])[0].man);
  }
  void LookAtTheTwo(uint32_t mate, uint32_t opponent) {
    opponent_motion_ = Motion(opponent);
    mate_motion_ = Motion(mate);
  }
  float Apart() { return Ask<float>(pes_fn_140A8F890, opponent_motion_ + kMotionPosition, mate_motion_ + kMotionPosition); }
  // Where both will be in half a second.
  float ApartInAMoment() {
    Ahead(mate_motion_, frame_ + 0x30);
    Ahead(opponent_motion_, frame_ + 0x58);
    return Ask<float>(pes_fn_140A8F890, frame_ + 0x58, frame_ + 0x30);
  }
  uint32_t LongChoice() { return Ask<uint32_t>(pes_fn_142135230, thought_, t_at_); }
  // A pass to the long choice goes high; from out wide and far enough forward, into the cross.
  void MakeItTheCrossIfWideAndAhead() {
    const uint64_t p = Ask<uint64_t>(pes_fn_140A57800, ball_);
    PassHow how = kLofted;
    if (std::fabs(At<float>(p + 8)) > At<float>(field_ + 4) * kNumbers.half) {
      const float forward = he_.forward;
      const uint64_t again = Ask<uint64_t>(pes_fn_140A57800, ball_);
      if (forward * At<float>(again) > At<float>(field_ + 0x18) * kNumbers.half) how = kIntoTheCross;
    }
    answer_.how = how;
  }
  int BallCode() {
    const uint64_t got = Ask<uint64_t>(pes_fn_140A84F20, Player());
    return int(At<uint32_t>(got + 4));
  }
  uint32_t TicksOf(float seconds) { return Ask<uint32_t>(pes_fn_1404F6110, seconds); }
  float InterceptionOf(uint32_t) {
    const float a = Ask<float>(pes_fn_140A71220, Analysis(), uint32_t(Forward()));
    return Ask<float>(pes_fn_140481B00, pass_ + kPassPath, a);
  }
  bool IsTheTwoManMatch() const { return At<int32_t>(match_ + kMatchTwoMen) != 0; }
  uint32_t SecondTaker() const { return At<uint32_t>(match_ + kMatchSecondTaker); }
  void AnswerHitItAnywhere() {
    Start(kPassTo);
    answer_.unknown_11 = 1;
    answer_.how = kIntoTheCross;
  }

 private:
  int Forward() const { return int(he_.forward); }  // PES cuts the direction of attack to a whole number here
  void Ahead(uint64_t motion, uint64_t at) {
    const float ticks = float(Whole(TicksPerSecondF() * kNumbers.half + kNumbers.half));
    for (int axis = 0; axis < 3; ++axis)
      At<float>(at + axis * 4) = ticks * At<float>(motion + kMotionSpeed + axis * 4) + At<float>(motion + kMotionPosition + axis * 4);
  }

  uint64_t ranges_ = 0, set_pieces_ = 0, ball_ = 0, field_ = 0, pads_ = 0, side_object_ = 0, pad_ = 0, pass_ = 0;
  uint64_t opponent_motion_ = 0, mate_motion_ = 0;
  float goal_measure_ = 0.f;
  bool two_man_ = false, steered_pair_ = false, in_the_box_ = false, long_shot_ = false, dead_ball_man_ = false;
};

void KickOffReplaced(PesState& s) {
  KickOffTaker he(s);
  KickOff(he);
}
void GoalKickReplaced(PesState& s) {
  GoalKickTaker he(s);
  GoalKick(he);
}
void PenaltyReplaced(PesState& s) {
  PenaltyTaker he(s);
  Penalty(he);
}
void ThrowInReplaced(PesState& s) {
  ThrowInTaker he(s);
  ThrowIn(he);
}
void CornerReplaced(PesState& s) {
  CornerTaker he(s);
  Corner(he);
}
void FreeKickReplaced(PesState& s) {
  FreeKickTaker he(s);
  FreeKick(he);
}

}  // namespace

PES_REPLACE(142137180, KickOffReplaced, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE(142136F00, GoalKickReplaced, {s.gpr[RCX] + kThoughtStepBegan, 8}, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE(1421373A0, PenaltyReplaced, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE(142137460, ThrowInReplaced, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE(142135EE0, CornerReplaced, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE(142136330, FreeKickReplaced, {s.gpr[RDX], sizeof(Answer)})
