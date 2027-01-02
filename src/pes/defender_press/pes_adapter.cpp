// Between PES's match and press.hpp: who marks the man on the ball (0x140531810), who is told to face him (0x140536210) and who comes to help
// (0x140634470 with the eleven functions only it calls). docs/re/pes-re-defensive-shape.md 5, pes-re-press-coord.md, pes-re-press-eval.md.
#include <cmath>

#include "../angles.hpp"
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "press.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140A3E7D0) X(140A3C8F0) X(140A3C9B0) X(140A4EDF0) X(140526430) X(140529D30) X(1408C50A0) X(14052C440) X(140531E00) X(140A42940) X(140A40820) \
  X(140A401C0) X(140A604D0) X(14063FDC0) X(140A74EC0) X(140A53DA0) X(140587E20) X(140439FE0) X(140A55D40) X(140A63830) X(140A51D50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::defender_press;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8 };

// The marking of one team while it is made: opponents and defenders by their number in the team.
struct Marking {
  uint32_t marked_before_by[kTeamSize];  // the opponent's marker, as player
  uint8_t unknown_2C[0x58];
  uint32_t marked_by[kTeamSize], marks[kTeamSize];
  uint8_t unknown_DC[0x1C58];
  float weight[kTeamSize];
  uint8_t unknown_1D60[0];
};
static_assert(offsetof(Marking, marked_by) == 0x84 && offsetof(Marking, marks) == 0xB0 && offsetof(Marking, weight) == 0x1D34);
constexpr uint64_t kMarkingSteeredPresser = 0x1B4C;

struct Side {
  uint64_t teams, unknown_08;
  int32_t side;
};

constexpr uint64_t kTeamToBeMarked = 0x6DC;       // an opponent who gets a marker before all others (INF)
constexpr uint64_t kTeamKeeperComesOut = 0x6E7;   // INF
constexpr uint64_t kTeamCarrierSide = 0x6EC;      // 0, 1: the way to block runs along the field's length
constexpr uint64_t kTeamCuts = 0x620, kTeamLetsGoOf = 0xC1C, kTeamPlaces = 0x4B4C;
constexpr uint64_t kTeamSandwiches = 0xB716, kTeamWishes = 0xB774, kTeamOnlyRuns = 0xB748;
constexpr uint64_t kTeamPressReasons = 0xB88C, kTeamStaysWithHisMan = 0xB8C4;  // the last INF
constexpr uint64_t kTeamReasonThreeMan = 0x4B10;
constexpr int kReasonThree = 3;  // nothing read here writes it
constexpr int kOnlyRuns = 0x24;
constexpr uint64_t kThinksOrder = 0x20, kPlayerSkills = 0x40;
constexpr int kTrackBack = 23, kPressesInPairs = 5;  // the first a skill, the second among what a team's level allows
constexpr uint64_t kMainDrill = 0x3B0, kDrillKind = 0x8C, kDrillRuns = 0x9C, kDrillLeavesOut = 0xE664;
constexpr uint64_t kBallHeight = 0x04, kBallRise = 0x18, kBallPhase = 0x2920;  // INF, the last two
constexpr int kBallHeld = 4;
constexpr uint64_t kAnalysisSceneOf = 0x251F8;
constexpr uint64_t kMatchJustLost = 0x14C8;
constexpr int kEventShortPass = 1;
constexpr int kDefensiveStyle = 4, kContainmentArea = 5, kFrontline = 0, kWide = 1;  // toggles of the team's tactics

bool IsASave(int event) { return event >= 9 && event <= 14; }  // INF
constexpr int kKickIsOver = 9, kTrapIsOver = 22;  // of the motion's flags (INF)

// He dribbles, traps or kicks.
bool PlaysTheBall(const Running& his) {
  if (Dribbles(his.motion)) return true;
  return (Traps(his.motion) && !(his.flags >> kTrapIsOver & 1)) || (Kicks(his.motion) && !(his.flags >> kKickIsOver & 1));
}

class Defence : protected Match {
 public:
  // `team` is a copy PES works the new orders out on, but for the first man.
  Defence(PesState& s, const Side& side, uint64_t team) : Match(s, side.teams, side.side), side_given_(side), team_(team) {}

 protected:
  // Who has the ball, or else who of the others goes for it.
  uint32_t Carrier() {
    const uint32_t touched = LastTouch();
    return IsPlayer(touched) ? touched : At<uint32_t>(TeamOf(Opposite(side_)) + kTeamGoesForTheBall);
  }
  uint32_t Goer() const { return At<uint32_t>(team_ + kTeamGoesForTheBall); }
  int32_t& OrderOf(uint32_t number) { return At<int32_t>(team_ + kTeamOrders + 4 * uint64_t(number)); }
  void Give(uint32_t number, int order) { Call(s_, pes_fn_140A42940, team_, number, order); }
  void TakeBack(uint32_t number) { Call(s_, pes_fn_140A40820, team_, number); }
  int LineOfNumber(uint32_t number) const { return At<int32_t>(team_ + kTeamLines + kLineBytes * number); }
  uint32_t Player(int number) const { return uint32_t(side_ * kTeamSize + number); }
  float Forward() const { return float(At<int8_t>(team_ + kTeamForward)); }
  bool InPlay() const { return Play() == kInPlay; }

  const Side& side_given_;
  const uint64_t team_;
};

// ---- The first man -------------------------------------------------------------------------------------------------------------------------------

class FirstMan : Defence {
 public:
  FirstMan(PesState& s, Marking& marking, const Side& side, int8_t forward)
      : Defence(s, side, Call<uint64_t>(s, pes_fn_140A48A30, Main(), side.side)), marking_(marking), forward_(forward) {}

  void Mark() {
    MarkTheOneToBeMarked();
    LeaveTheChaserOnTheCarrier();
    MarkByTheSheet();
    Call(s_, pes_fn_140531E00, AddressOf(marking_), AddressOf(side_given_));  // a team steered by hand
  }

 private:
  void Pair(uint32_t opponent, uint32_t defender) {
    if (opponent < kTeamSize) {
      marking_.marked_by[opponent] = defender;
      if (defender < kTeamSize) marking_.marks[defender] = opponent;
    }
    if (defender < kTeamSize) marking_.weight[defender] = 1;
  }

  void MarkTheOneToBeMarked() {
    const uint32_t opponent = At<uint32_t>(team_ + kTeamToBeMarked);
    if (!IsPlayer(opponent) || SideOf(opponent) == side_ || Call<bool>(s_, pes_fn_140A3C8F0, match_, opponent)) return;
    const uint32_t before = marking_.marked_before_by[opponent % kTeamSize];
    Pair(opponent % kTeamSize, NumberOf(IsPlayer(before) ? before : Call<uint32_t>(s_, pes_fn_140A4EDF0, teams_, side_, opponent, 0)));
  }

  void LeaveTheChaserOnTheCarrier() {
    constexpr int kHighPass = 3, kCorner = 4;
    const uint32_t chaser = Goer();
    const uint64_t event = Event(0);
    const int restart = At<int32_t>(event + kEventRestart);
    if (At<uint8_t>(team_ + kTeamHasTheBall) || !IsPlayer(chaser) || (At<int32_t>(event) == kHighPass && (restart == kCorner || restart == kFreeKick))) return;
    const uint32_t carrier = Carrier();
    if (!IsPlayer(carrier)) return;
    const Vec3 &his = Position(carrier), &mine = Position(chaser);
    const Running& motion = MotionOf(chaser);
    const int event_kind = At<int32_t>(event);
    const bool under_a_high_ball = At<float>(ball_ + kBallHeight) > kPes.first.ball_is_high && !IsASave(event_kind) &&
                                   Between(mine, BallToMeet()) < kPes.first.near_the_high_ball;
    const Chaser he = {
        .to_the_carrier_squared = SquaredBetween(his, mine),
        .already_his_man = marking_.marked_before_by[carrier % kTeamSize] == chaser,
        .is_out_of_it = Call<bool>(s_, pes_fn_140529D30, AddressOf(motion)),
        .is_on_the_ball = IsToPlayIt(chaser) || PlaysTheBall(motion) || under_a_high_ball,
        .waits = At<int32_t>(Body(chaser) + kMotionAction) == kWaitTimer,
        .guards_the_goal = Call<float>(s_, pes_fn_140526430, AddressOf(side_given_), AddressOf(mine), AddressOf(his), forward_, 0) == 0,
        .keeper_had_it = IsASave(event_kind)};
    if (StaysWithTheCarrier(he)) Pair(carrier % kTeamSize, chaser % kTeamSize);
  }

  // What he is about to do is a pass, a cross, a clearance or a shot.
  bool IsToPlayIt(uint32_t player) {
    constexpr int kFirstPass = 0x12, kLastPass = 0x16, kThroughPass = 0x18, kShot = 0x19;
    const int order = At<int32_t>(Think(player) + kThinksOrder);
    return (order >= kFirstPass && order <= kLastPass) || order == kThroughPass || order == kShot;
  }

  // The team sheet can give a man an opponent of his own.
  void MarkByTheSheet() {
    constexpr int kSheetInUse = 3;
    for (int number = 0; number < kTeamSize; ++number) {
      if (At<int32_t>(match_ + kMatchRestart) == kFreeKick && Call<bool>(s_, pes_fn_140A3C9B0, match_, Player(number))) continue;  // he stands in the wall
      const int his = Call<int>(s_, pes_fn_1408C50A0, team_ + kTeamSheet, number, kSheetInUse);
      if (his >= kTeamSize) continue;
      const uint32_t opponent = uint32_t(Opposite(side_) * kTeamSize + his);
      if (!IsPlayer(opponent) || !IsOnThePitch(opponent) || IsSteeredByHand(Player(number))) continue;
      if (InPlay() ? Call<bool>(s_, pes_fn_14052C440, AddressOf(side_given_), opponent) : Call<bool>(s_, pes_fn_140A3C8F0, match_, opponent)) continue;  // he has the ball, or takes the kick
      marking_.marked_by[his] = uint32_t(number);
      marking_.marks[number] = uint32_t(his);
      marking_.weight[number] = 1;
    }
  }

  Marking& marking_;
  const int8_t forward_;
};

// ---- Who faces the carrier -----------------------------------------------------------------------------------------------------------------------

class Facing : Defence {
 public:
  using Defence::Defence;

  void Order() {
    const uint32_t touched = LastTouch();
    const bool nobody = NobodyIsNeeded(touched);
    if (At<uint8_t>(team_ + kTeamKeeperComesOut) &&
        std::sqrt(At<Distances>(analysis_ + kAnalysisBallDistances).Squared(Keeper())) < kPes.first.keeper_comes_out)
      return;
    if (nobody) return;
    const uint8_t kind = At<uint8_t>(match_ + kMatchKind);
    if (kind == 3 || (kind >= 8 && kind <= 10)) Send(At<Distances>(analysis_ + kAnalysisBallTimes).of[side_][0].player);  // training: the first at the ball
    if (const uint64_t drill = At<uint64_t>(Main() + kMainDrill); drill && At<uint8_t>(drill + kDrillRuns)) {
      constexpr uint32_t kOneAlwaysGoes = 0x200424, kNobodyGoes = 0x19;
      const uint32_t which = At<uint32_t>(drill + kDrillKind);
      if (which < 22 && (kOneAlwaysGoes >> which & 1)) return SendInADrill(drill);
      if (which == kNobodyGoes) return;
    }
    const uint32_t carrier = IsPlayer(touched) ? touched : At<uint32_t>(TeamOf(Opposite(side_)) + kTeamGoesForTheBall);
    for (int number = 0; number < kTeamSize; ++number) {
      const uint32_t marked = At<uint32_t>(team_ + kTeamMarks + 4 * number);
      if (IsPlayer(marked) && marked == carrier && IsOnThePitch(Player(number))) return Send(Player(number));
    }
    for (int number = 0; number < kTeamSize; ++number)
      if (OrderOf(number) == kMatchUp) TakeBack(number);
  }

 private:
  uint32_t& TheMan() { return At<uint32_t>(team_ + kTeamFacesTheCarrier); }
  void Send(uint32_t player) {
    TheMan() = player;
    Give(NumberOf(player), kMatchUp);
  }

  bool NobodyIsNeeded(uint32_t touched) {
    constexpr int kThrowIn = 3;
    if (!InPlay() && (At<int32_t>(Event(0) + kEventRestart) != kThrowIn || At<int32_t>(match_ + kMatchRestart) != kThrowIn)) return true;
    if (IsPlayer(touched) && SideOf(touched) == side_) return true;
    if (At<int32_t>(ball_ + kBallPhase) == kBallHeld && (At<uint8_t>(analysis_ + kAnalysisSceneOf) || At<uint8_t>(analysis_ + kAnalysisSceneOf + 1))) return true;
    for (int number = 0; number < kTeamSize; ++number) {
      const Running& his = MotionOf(Player(number));
      if (his.contact_frame != 0 && his.frame <= his.contact_frame && PlaysTheBall(his)) return true;  // one of ours has it
    }
    return false;
  }

  void SendInADrill(uint64_t drill) {
    constexpr float kNotPressingYet = 15, kNever = 1e8f;
    float best = kNever;
    TheMan() = kNobody;
    for (int number = 0; number < kTeamSize; ++number) {
      const uint32_t player = Player(number);
      if (!IsOnThePitch(player) || At<uint8_t>(drill + kDrillLeavesOut + player)) continue;
      float time = At<Distances>(analysis_ + kAnalysisBallTimes).Squared(player);
      if (At<int32_t>(Body(player) + kMotionAction) != kPress) time += kNotPressingYet;
      if (time < best) TheMan() = player, best = time;
    }
    if (IsPlayer(TheMan())) Give(NumberOf(TheMan()), kMatchUp);
  }
};

// ---- The second man ------------------------------------------------------------------------------------------------------------------------------

struct Pressers {
  uint32_t carrier, first, second;
};

class SecondMan : Defence {
 public:
  SecondMan(PesState& s, Pressers& p, const Side& side, uint64_t team) : Defence(s, side, team), p_(p) {}

  void Order() {
    int level = Level();
    if (!Call<bool>(s_, pes_fn_140A604D0, AddressOf(level), kPressesInPairs)) return;
    for (uint32_t number = 0; number < kTeamSize; ++number)
      if (!IsPlayer(p_.second) || number != p_.second % kTeamSize) ReasonOf(number) = kNoReason;
    if (IsPlayer(p_.second)) KeepOrRelease();
    p_.carrier = CarrierOnHisFeet();
    if (!IsPlayer(p_.carrier)) return;
    p_.first = At<uint32_t>(team_ + kTeamFacesTheCarrier);
    if (!InPlay() || KeeperHasTheBall()) return;
    const Reason reason = Situation();
    if ((reason != kAtHisHeels && !IsPlayer(p_.first)) || !MayASecondCome(reason) || BallIsHigh()) return;
    const bool wanted = HelpIsWanted();
    if (reason == kAtHisHeels) {
      const uint32_t player = NearestButTheFirst();
      if (IsPlayer(player)) Send(player, kAtHisHeels);
    } else if (reason == kSandwiches) {
      for (uint32_t number = 0; number < kTeamSize; ++number) {
        if (At<int32_t>(team_ + kTeamWishes + 4 * number) != kSandwich) continue;
        Give(number, kSandwich);
        ReasonOf(number) = kSandwiches;
      }
    } else if (reason != kHelps || wanted) {
      p_.second = Choose(reason, wanted);
    }
  }

 private:
  int Level() const { return At<uint8_t>(team_ + kTeamLevelIsOff) ? 0 : At<int32_t>(team_ + kTeamLevel); }
  int AttackLevel() const { return At<int32_t>(team_ + kTeamAttackLevel); }
  bool ChasesTheGame() const { return At<uint8_t>(team_ + kTeamChasesTheGame) != 0; }
  bool IsMostAggressive() const { return At<int32_t>(team_ + kTeamDefends) == kMostAggressive; }
  int16_t& ReasonOf(uint32_t number) { return At<int16_t>(team_ + kTeamPressReasons + 2 * uint64_t(number)); }
  uint32_t& LetsGoOf(uint32_t number) { return At<uint32_t>(team_ + kTeamLetsGoOf + 4 * uint64_t(number)); }
  bool StaysWithHisMan(uint32_t number) const { return At<uint8_t>(team_ + kTeamStaysWithHisMan + number) != 0; }
  float OurGoalwards() const { return OwnGoalwards(team_); }
  // Seen from the place, within so many metres and so wide a cone (the whole angle) about the direction.
  bool StandsIn(uint32_t player, const Vec3& place, float direction, float cone, float within) {
    return Call<bool>(s_, pes_fn_140A53DA0, teams_, player, AddressOf(place), direction, cone, within, 0.0f);
  }
  // By the orders as they stand in the match; `team_` is the copy the new ones are worked out on.
  uint32_t FirstByOrder() {
    const uint64_t team = TeamOf(side_);
    for (int number = 0; number < kTeamSize; ++number)
      if (At<int32_t>(team + kTeamOrders + 4 * number) == kMatchUp) return Player(number);
    return kNobody;
  }

  void Send(uint32_t player, Reason reason) {
    Give(player % kTeamSize, kPress);
    ReasonOf(player % kTeamSize) = int16_t(reason);
    p_.second = player;
  }

  uint32_t CarrierOnHisFeet() {
    const uint32_t touched = LastTouch();
    if (IsPlayer(touched)) return touched;
    const uint32_t other = At<uint32_t>(TeamOf(Opposite(side_)) + kTeamGoesForTheBall);
    return IsPlayer(other) && !IsOutOfIt(MotionOf(other).motion) ? other : kNobody;
  }

  // The ball is up, will be up or leaps.
  bool BallIsHigh() {
    float height = At<float>(ball_ + kBallHeight);
    if (!(height > 0)) height = BallNow().y;
    return height > kPes.second.ball_is_high || At<float>(ball_ + kBallRise) > kPes.second.ball_is_high;
  }

  // The nearest to the carrier, but not the one who faces him already.
  uint32_t NearestButTheFirst() {
    const Nearest* ours = NearestTo(Carrier()).of[side_];
    return ours[0].player == FirstByOrder() ? ours[1].player : ours[0].player;
  }

  // ---- is one needed

  Reason Situation() {
    if (IsPlayer(ManAtHisHeels())) return kAtHisHeels;
    if (IsOrdered(kGegenpress)) return kHelps;
    if (CarrierIsShutIn()) return kShutIn;
    if (At<uint8_t>(team_ + kTeamSandwiches)) return kSandwiches;
    return ForwardPassJustCame() ? kAfterAPass : kHelps;
  }

  uint32_t ManAtHisHeels() {
    const auto& n = kPes.situation;
    const uint32_t carrier = Carrier();
    if (!IsPlayer(carrier) || (BallIsHigh() && IsPlayer(Goer()))) return kNobody;
    const uint32_t player = NearestButTheFirst();
    if (!IsPlayer(player) || Call<bool>(s_, pes_fn_140A55D40, Pads(), side_, 2)) return kNobody;
    const bool shoots = MotionOf(carrier).motion == kShoots;
    const uint32_t number = player % kTeamSize;
    if (StaysWithHisMan(number) || (LineOfNumber(number) == kDefence && !shoots) || IsOutOfIt(MotionOf(player).motion)) return kNobody;
    const float distance = IsPlayer(LastTouch()) ? std::sqrt(At<Distances>(analysis_ + kAnalysisBallDistances).Squared(player)) : Between(Position(player), BallToMeet());
    return distance < (shoots ? n.at_a_shooters_heels : n.at_his_heels) ? player : kNobody;
  }

  // He is where our tactics want him, with one of ours beside or behind him.
  bool CarrierIsShutIn() {
    const auto& n = kPes.situation;
    const Vec3& he = Position(p_.carrier);
    const float box_edge = FieldAt(kFieldBoxHalfWidth), wide = std::abs(he.z);
    if (Tactic(kContainmentArea) == kWide ? wide < box_edge : wide > box_edge - n.middle_ends_inside_the_box) return false;
    const uint32_t first = FirstByOrder();
    if (!IsPlayer(first) || LineOfNumber(first % kTeamSize) == kAttack) return false;
    const float inwards = he.z > 0 ? 180.0f : 0.0f, our_attack = At<float>(team_ + kTeamAttackHeading);
    for (int number = 0; number < kTeamSize; ++number) {
      const uint32_t player = Player(number);
      if (IsOnThePitch(player) && (StandsIn(player, he, inwards, n.inside_cone, n.inside_within) || StandsIn(player, he, our_attack, n.behind_cone, n.behind_within))) return true;
    }
    return false;
  }

  bool ForwardPassJustCame() {
    const auto& n = kPes.situation;
    uint64_t touches;
    Call(s_, pes_fn_140A3E7D0, Events(), AddressOf(touches), 0);
    if (Call<bool>(s_, pes_fn_140A63830, teams_, touches)) return false;
    const uint64_t event = Event(0);
    if (At<int32_t>(event) != kEventShortPass || uint32_t(Since(event)) > uint32_t(Fps() * int(n.pass_seconds))) return false;
    const uint32_t passer = EventBy(Event(0));
    if (!IsPlayer(passer)) return false;
    const float their_attack = At<int8_t>(TeamOf(Opposite(side_)) + kTeamForward) == -1 ? 270.0f : 90.0f;
    return !(AngleBetween(their_attack, Bearing(Position(passer), Position(p_.carrier))) > n.pass_goes_forward);
  }

  bool MayASecondCome(Reason reason) {
    const auto& n = kPes.second;
    if (At<float>(ball_ + kBallHeight) > n.ball_is_high || IsPlayer(Goer())) return false;
    if (ChasesTheGame() || IsOrdered(kGegenpress) || AttackLevel() >= kAllForward || reason == kAtHisHeels || FirstManHasHim()) return true;
    return !(AngleBetween(Facing(Body(p_.carrier)), Wrapped(At<float>(team_ + kTeamAttackHeading))) > n.carrier_turned_from_our_goal);
  }

  bool FirstManHasHim() {
    const auto& n = kPes.second;
    const float distance = std::sqrt(NearestTo(p_.carrier).Squared(p_.first));
    if (distance < n.first_is_there) return true;
    if (distance > n.first_is_away) return false;
    return StandsIn(p_.first, Position(p_.carrier), WayToBlock(), n.first_blocks_cone, n.first_blocks_within);
  }

  float WayToBlock() {
    constexpr uint64_t kAnalysisGoalDistances[] = {0x228EC, 0x22AD4};  // by the way the team attacks
    const int8_t forward = At<int8_t>(team_ + kTeamForward);
    const int along = At<int32_t>(team_ + kTeamCarrierSide);
    if (along == 0) return forward > 0 ? 180.0f : 0.0f;
    if (along == 1) return forward < 1 ? 180.0f : 0.0f;
    if (At<Distances>(analysis_ + kAnalysisGoalDistances[forward != 1]).Squared(p_.carrier) >= kPes.second.carrier_near_goal_squared) return OurGoalwards();
    return Wrapped(Call<float>(s_, pes_fn_140587E20, analysis_, side_, p_.carrier));
  }

  bool LostItJustNow() {
    return Call<uint32_t>(s_, pes_fn_140A74EC0, Events(), match_) < uint32_t(Fps() * int(kPes.second.after_loss_seconds)) &&
           At<int32_t>(match_ + kMatchJustLost + 4 * Opposite(side_)) == 1;
  }

  // Not only at his heels, or shut in: a second man comes on principle.
  bool HelpIsWanted() {
    const float forward = Forward();
    if (Tactic(kDefensiveStyle) == kFrontline && forward * BallToCome().x > 0) return true;
    const Vec3& ball = BallToMeet();
    return (forward * ball.x < kPes.second.box_line_adds - FieldAt(kFieldBoxLine) && std::abs(ball.z) < FieldAt(kFieldGoalAreaHalfWidth)) || ChasesTheGame() || IsMostAggressive() ||
           IsOrdered(kGegenpress) || IsOrdered(kTightMarking, p_.carrier) || AttackLevel() >= kAllForward || Level() / 100 == kHighestLevel || LostItJustNow();
  }
  Vec3 BallToCome() {
    Vec3 to;
    Call(s_, pes_fn_14063FDC0, AddressOf(to), teams_);
    return to;
  }

  // ---- who it is

  uint32_t Choose(Reason reason, bool wanted) {
    const auto& n = kPes.who;
    const Vec3& carrier = Position(p_.carrier);
    const float forward = Forward();
    const Line from = LineOfTheSecond(Line(LineOfNumber(NumberOf(p_.first))), wanted);
    const bool ordered = IsOrdered(kGegenpress);
    if (ordered && -forward * carrier.x < -forward * At<float>(analysis_ + kAnalysisOffsideLines + kOffsideLineBytes * Opposite(side_))) return kNobody;
    Will will = {.level = Level() / 100, .attack_level = AttackLevel(), .gegenpress = ordered, .most_aggressive = IsMostAggressive(), .chases_the_game = ChasesTheGame()};
    will.long_enough = uint32_t(int64_t(FpsAsFloat() * n.all_out_after_seconds + 0.5f)) < At<uint32_t>(team_ + kTeamChasesFor);
    const bool tight = IsOrdered(kTightMarking, p_.carrier) || (AttackLevel() >= kAllForward && !Call<bool>(s_, pes_fn_140A55D40, Pads(), side_, 2));

    for (const Nearest& next : NearestTo(p_.carrier).of[side_]) {
      const uint32_t player = next.player, number = player % kTeamSize;
      if (!IsPlayer(player) || !IsOnThePitch(player) || player == p_.first || (will.gegenpress && IsSteeredByHand(player)) || IsOutOfIt(MotionOf(player).motion)) continue;
      if (At<int32_t>(team_ + kTeamPositions + 4 * number) == 0 || IsOrdered(kCounterTarget, player) || At<int32_t>(team_ + kTeamOnlyRuns + 4 * number) == kOnlyRuns) continue;
      if (LostItJustNow()) will.gegenpress = true;  // and stays so for those after him
      const Line line = Line(LineOfNumber(number));
      if (reason == kShutIn && !LineMayGo(line, will, HasTrackBack(player))) continue;
      const Vec3& he = Position(player);
      const Reach reach = {.from_the_carrier = std::sqrt(NearestTo(p_.carrier).Squared(player)),
                           .already_he = player == p_.second,
                           .tight_marking = tight,
                           .carrier_runs_at_him = will.level == kHighestLevel && CarrierRunsAt(he),
                           .is_past_the_carrier = (forward * 0.0f + carrier.x) * forward < forward * he.x};
      if (!IsInReach(reach, will, reason) || MustStay(player, reason)) continue;
      if (reason == kHelps && (!(line == from || will.gegenpress) || line == kDefence || OrderOf(number) == kGoalCover ||
                               FromTheFirst(he) < (reach.already_he ? n.already_he_from_another_side : n.from_another_side)))
        continue;
      if (reason == kShutIn && ((!reach.already_he && FromTheFirst(he) < n.shut_in_from_another_side) ||
                                forward * he.x - n.out_of_place > forward * At<Vec3>(team_ + kTeamPlaces + sizeof(Vec3) * number).x + (reach.already_he ? n.out_of_place_already_he_adds : 0)))
        continue;
      if (reason == kAfterAPass) LetGoOfHisMan(player);
      Send(player, reason);
      return player;
    }
    return kNobody;
  }

  bool HasTrackBack(uint32_t player) {
    return At<uint32_t>(Gifts(player) + kPlayerSkills) >> kTrackBack & 1;
  }

  bool CarrierRunsAt(const Vec3& he) {
    const auto& n = kPes.who;
    if (Call<bool>(s_, pes_fn_140A51D50, teams_, Opposite(side_))) return false;
    const uint64_t body = Body(p_.carrier);
    if (!(Speed(body) > n.carrier_runs)) return false;
    const float course = Course(body);
    return AngleBetween(Wrapped(course), Bearing(Position(p_.carrier), he)) < n.runs_towards_him;
  }

  // Seen from the carrier: how far round from the first man he stands.
  float FromTheFirst(const Vec3& he) {
    const Vec3& carrier = Position(p_.carrier);
    return AngleBetween(Bearing(carrier, Position(p_.first)), Bearing(carrier, he));
  }

  // The pass is played: the man he marked, or the one who played it, is his no more.
  void LetGoOfHisMan(uint32_t player) {
    const uint32_t number = player % kTeamSize;
    const int order = OrderOf(number);
    uint32_t man = order == kMark ? At<uint32_t>(team_ + kTeamMarks + 4 * number) : order == kPassCourseCut ? At<uint32_t>(team_ + kTeamCuts + 4 * number) : kNobody;
    if (!IsPlayer(man)) {
      man = kNobody;
      const uint32_t passer = EventBy(Event(0));
      if (IsPlayer(passer) && SideOf(passer) != side_ && IsStrike(At<int32_t>(Event(0))) && NearestTo(player).Squared(passer) < kPes.who.new_man_squared) man = passer;
    }
    if (IsPlayer(man)) LetsGoOf(number) = man;
  }

  // The man he marks may not be left alone.
  bool MustStay(uint32_t player, int reason) {
    const auto& n = kPes.leaves;
    const uint32_t number = player % kTeamSize, marked = At<uint32_t>(team_ + kTeamMarks + 4 * number);
    if (!IsPlayer(marked) || IsOrdered(kGegenpress) || reason == kAtHisHeels || reason == kSandwiches) return false;
    const bool tight = IsOrdered(kTightMarking, marked), stays = StaysWithHisMan(number);
    if (tight || reason == kAfterAPass || reason == kShutIn) return tight || stays;
    const Vec3 ball = BallToCome();
    if (SquaredBetween(Position(player), ball) < n.to_the_ball_squared) return false;
    if (stays) return true;
    const Vec3& man = Position(marked);
    const float forward = Forward(), line = At<float>(analysis_ + kAnalysisOffsideLines + kOffsideLineBytes * side_);
    const auto is_beyond = [&](float from, float by) { return (forward * by + from) * forward < forward * man.x; };
    if (!is_beyond(line, n.man_near_our_line)) return true;
    if (forward * man.x > forward * line + n.man_far_from_our_line || is_beyond(ball.x, n.man_up_from_the_ball)) return false;
    const float down_to = std::abs(line - man.x) + n.other_behind_the_line;
    const uint32_t first = FirstByOrder(), keeper = Keeper();
    for (int other = 0; other < kTeamSize; ++other) {
      const uint32_t mate = Player(other);
      if (IsOnThePitch(mate) && mate != player && mate != first && mate != keeper && OrderOf(other) == kNothing && !IsOutOfIt(MotionOf(mate).motion) &&
          StandsIn(mate, man, OurGoalwards(), n.other_cone, down_to))
        return false;  // that one takes him over
    }
    return true;
  }

  // ---- how long he stays

  void KeepOrRelease() {
    const uint32_t number = p_.second % kTeamSize;
    if (Stays(number)) {
      Give(number, kPress);
      if (ForgetsHisMan(number)) LetsGoOf(number) = kNobody;
      return;
    }
    if (OrderOf(number) != kMatchUp) TakeBack(number);
    LetsGoOf(number) = kNobody;
    ReasonOf(number) = kNoReason;
    p_.second = kNobody;
  }

  bool Stays(uint32_t number) {
    const auto& n = kPes.stays;
    const uint32_t me = Player(int(number));
    if (!InPlay() || OrderOf(number) != kPress || KeeperHasTheBall() || p_.carrier != CarrierOnHisFeet()) return false;
    const int reason = ReasonOf(number);
    if (reason == kAtHisHeels && ManAtHisHeels() != me) return false;
    if (IsPlayer(Goer()) && (BallIsHigh() || Goer() != FirstByOrder())) return false;
    if (reason == kReasonThree && p_.first != At<uint32_t>(team_ + kTeamReasonThreeMan)) return true;
    if (MustStay(me, reason)) return false;
    if (reason == kAtHisHeels) {
      const uint32_t carrier = Carrier();
      if (!IsPlayer(carrier) || SquaredBetween(Position(me), Position(carrier)) >= n.at_his_heels_squared) return false;
    }
    if (IsPlayer(p_.first) && IsPlayer(p_.carrier)) {
      const Vec3 &carrier = Position(p_.carrier), &first = Position(p_.first), &ball = BallToMeet();
      if (!IsPlayer(LastTouch()) && Between(first, ball) < Between(carrier, ball)) return false;  // the ball is ours already
      if ((reason == kShutIn || reason == kHelps) && !ChasesTheGame()) {
        if (!IsOrdered(kGegenpress) && AngleBetween(Bearing(carrier, first), Bearing(carrier, Position(me))) < n.same_side) return false;
        if (LineOfNumber(number) == kDefence) return false;
      }
    }
    struct Since {
      int32_t order, from, now;
    };
    const Since& since = At<Since>(Call<uint64_t>(s_, pes_fn_140A401C0, team_ + kTeamOrderHistory + kOrderHistoryBytes * number, 0));
    return uint32_t(since.now - since.from) <= uint32_t(Fps() * int(n.seconds)) || !IsPlayer(p_.first) || NearestTo(p_.first).Squared(me) <= n.first_is_near_squared;
  }

  // On his way to the carrier he covers the man he comes from, until he is there or that man is no danger any more.
  bool ForgetsHisMan(uint32_t number) {
    const auto& n = kPes.stays;
    const uint32_t me = Player(int(number)), his = LetsGoOf(number);
    if (!IsPlayer(his) || !IsPlayer(p_.carrier)) return false;
    if (std::sqrt(NearestTo(me).Squared(p_.carrier)) < n.lets_go_of) return true;
    const auto from_the_carrier = [&](uint32_t player) { return Wrapped(Call<float>(s_, pes_fn_140439FE0, analysis_, p_.carrier, player)); };
    return AngleBetween(OurGoalwards(), from_the_carrier(his)) < n.man_straight_behind || AngleBetween(from_the_carrier(his), from_the_carrier(me)) > n.man_beside;
  }

  Pressers& p_;
};

// (marking, side, a copy of the team the marking is worked out on)
void MarkTheCarrier(PesState& s) { FirstMan(s, At<Marking>(s.gpr[RCX]), At<Side>(s.gpr[RDX]), At<int8_t>(s.gpr[R8] + kTeamForward)).Mark(); }
// (marking, side, the copy of the team)
void FaceTheCarrier(PesState& s) { Facing(s, At<Side>(s.gpr[RDX]), s.gpr[R8]).Order(); }
// (pressers, side, the copy of the team)
void SendASecondMan(PesState& s) { SecondMan(s, At<Pressers>(s.gpr[RCX]), At<Side>(s.gpr[RDX]), s.gpr[R8]).Order(); }

constexpr uint64_t kOrdersBytes = 4 * kTeamSize, kHistoriesBytes = kOrderHistoryBytes * kTeamSize, kPlacesBytes = kOrderPlaceBytes * kTeamSize;

}  // namespace

PES_REPLACE(140531810, MarkTheCarrier, {s.gpr[RCX] + offsetof(Marking, marked_by), 2 * kOrdersBytes}, {s.gpr[RCX] + offsetof(Marking, weight), kOrdersBytes},
            {s.gpr[RCX] + kMarkingSteeredPresser, sizeof(uint32_t)})
PES_REPLACE(140536210, FaceTheCarrier, {s.gpr[R8] + kTeamFacesTheCarrier, sizeof(uint32_t)}, {s.gpr[R8] + kTeamOrders, kOrdersBytes},
            {s.gpr[R8] + kTeamOrderHistory, kHistoriesBytes}, {s.gpr[R8] + kTeamOrderPlaces, kPlacesBytes})
PES_REPLACE(140634470, SendASecondMan, {s.gpr[RCX], sizeof(Pressers)}, {s.gpr[R8] + kTeamPressReasons, sizeof(int16_t) * kTeamSize}, {s.gpr[R8] + kTeamLetsGoOf, kOrdersBytes},
            {s.gpr[R8] + kTeamOrders, kOrdersBytes}, {s.gpr[R8] + kTeamOrderHistory, kHistoriesBytes}, {s.gpr[R8] + kTeamOrderPlaces, kPlacesBytes})
