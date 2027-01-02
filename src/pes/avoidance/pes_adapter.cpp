// Where PES asks whether a man's way leads too near to a mate: reads what avoidance.hpp asks for out of PES's match. Everything here knows PES's
// calling convention and addresses; nothing else in this directory does. The settings are described in docs/atlas/avoid.md (Dt18Atlas).
#include <cmath>

#include "../pes_replace.hpp"
#include "../runner_memory.hpp"
#include "avoidance.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(140A627E0) X(140479470) X(140A53F90) X(140A54130) X(140A3E940) X(140A3E190) X(140A6E150) \
  X(140A6E5E0) X(140A6E340) X(140A57710) X(140A6C990) X(1405B98C0) X(141E532D0) X(141E532E0) X(141E5D4C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::avoidance;
using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMainPads = 0x180;
constexpr uint64_t kMatchPlay = 0x116C, kMatchTicksInPlay = 0x119C, kMatchTicksWithTheBall = 0x11A0, kMatchOnPitch = 0x1748;
constexpr int kInPlay = 1;
constexpr uint64_t kAnalysisReceiver = 0x2483C, kAnalysisLastTouch = 0x24838, kAnalysisBallExpected = 0x2482C;  // INF, the first two
constexpr uint64_t kAnalysisNearest = 0x22E4C, kEachMan = 200, kEachSide = 0x58, kRanks = 0xB2;
constexpr uint64_t kTeamReceiver = 0x78, kTeamWay = 0x254, kTeamHasBall = 0x255, kTeamMenByTask = 0x64C, kTeamTaskOf = 0x678, kTeamPlaceKinds = 0x4C00,
                   kTeamUnknown_8C6C = 0x8C6C, kTeamOrders = 0xA2A0;
constexpr int kGoalkeeper = 0;
constexpr int kOrderWait = 0x11, kOrderMatchUp = 0x3A, kOrder_3E = 0x3E;
constexpr uint64_t kMotionFacing = 0x554, kMotionMovement = 0x574, kMotionOrder = 0x5D0;
constexpr uint64_t kInfoAction = 0x01, kInfoFlags = 0x08, kInfoActionFrame = 0x1A, kInfoTouchFrame = 0x1C, kInfoPosture = 0x40, kInfoWayHeMoves = 0x124;
constexpr uint32_t kHasTakenItDown = 1u << 22, kHasDoneAction8To10 = 1u << 9;  // INF
constexpr int kPostureStands = 1, kPosture_5 = 5;                              // INF
constexpr uint32_t kNobody = 0xFF;

// His order: what he does, where to and how fast. PES's detour may change any of it.
constexpr uint64_t kOrderBytes = 0x5CC;

// What the rule is given of the man.
struct Himself {
  int32_t unknown_00, player;
  uint8_t unknown_08[0x28];
  uint64_t constants, teams;
};
static_assert(offsetof(Himself, constants) == 0x30 && offsetof(Himself, teams) == 0x38);

// Where PES notes what became of it.
struct Verdict {
  uint8_t unknown_00[0x40];
  uint32_t gives_way_to;
};

enum Answer : int32_t { kWayIsFree = 5 };  // the others say how he is to go: PES's detour (0x1405B98C0)

// A mate and the room around him, as PES's 0x1405B98C0 wants it.
struct Obstacle {
  uint32_t who, whose_way;
  Vec3 centre;
  float way;
  Vec3 movement;  // metres a tick
  float speed, room, reach, runs_on, unknown_34, core;
  bool unknown_3C, stands;
};
static_assert(offsetof(Obstacle, movement) == 0x18 && offsetof(Obstacle, room) == 0x28 && offsetof(Obstacle, core) == 0x38 && offsetof(Obstacle, stands) == 0x3D);

Settings OwnersSettings(uint64_t avoid) {
  const auto field = [&](uint64_t at) { return At<float>(avoid + at); };
  return {.dist = field(0x18), .dist_inner = field(0x20), .dist_short = field(0x24), .dist_defence = field(0x1C),
          .kick_off_s = field(0x34), .corner_kick_s = field(0x14), .transition_s = field(0x4C)};
}

class KeepingClear {
 public:
  KeepingClear(PesState& s, const Himself& he, uint64_t order, uint64_t verdict)
      : s_(s), me_(he.player), side_(SideOf(he.player)), teams_(he.teams), analysis_(At<uint64_t>(he.teams + kTeamsAnalysis)), order_(order), verdict_(verdict),
        team_(Team(side_)), settings_at_(Call<uint64_t>(s, pes_fn_141E5D4C0, he.constants, kAvoid)), settings_(OwnersSettings(settings_at_)) {}

  int32_t Decide() {
    const GivesWay gives_way = ToWhom();
    if (gives_way == GivesWay::kToNobody || HasTheRightOfWay()) return kWayIsFree;
    return At<uint8_t>(team_ + kTeamHasBall) ? ClearOfMatesInAttack(gives_way) : ClearOfMatesWhoGoForTheBall();
  }

 private:
  static constexpr int kAvoid = 0x1B;  // of PES's tables of constants

  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Motion(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Info(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), player); }
  static uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
  uint32_t Carrier() { return Call<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  uint32_t Receiver() const { return At<uint32_t>(team_ + kTeamReceiver); }
  int32_t TaskOf(uint32_t mate) const { return At<int32_t>(team_ + kTeamTaskOf + mate % kTeamSize * 4); }  // the smaller, the more urgent
  float TicksPerSecond() { return Call<float>(s_, pes_fn_141E532D0); }
  uint32_t Ticks(float seconds) { return uint32_t(int64_t(TicksPerSecond() * seconds + 0.5f)); }

  bool KeeperHoldsTheBall() {
    uint32_t whoever = kNobody;
    return Call<bool>(s_, pes_fn_140A53F90, teams_, AddressOf(whoever));
  }

  // --- To whom he gives way

  GivesWay ToWhom() {
    if (KeeperHoldsTheBall()) return GivesWay::kWhileKeeperHolds;
    if (PlayHasJustBegun() || BallHasJustChangedSides()) return GivesWay::kToTheCarrier;
    if (At<int32_t>(Motion(me_) + kMotionOrder) == kOrderWait) return IsKeeperWhoWaitsForOpponents() ? GivesWay::kToNobody : GivesWay::kToTheCarrier;
    constexpr int kAnyPlan = 4;
    const bool carrier_wants_him = Call<bool>(s_, pes_fn_140A54130, teams_, me_, kAnyPlan);  // INF: the man with the ball, or about to get it, has him in mind
    return carrier_wants_him ? GivesWay::kToTheCarrier : GivesWay::kToEverybody;
  }

  bool PlayHasJustBegun() {
    constexpr int kRestarts = 0x24, kEvent_37 = 0x37, kKickOff = 1, kCornerKick = 4;
    constexpr uint64_t kEventRestart = 0x18;
    const uint64_t restart = Call<uint64_t>(s_, pes_fn_140A3E940, At<uint64_t>(teams_ + kTeamsBallEvents), kRestarts);
    if (At<int32_t>(restart) == kEvent_37) return false;
    const uint32_t ticks = At<uint32_t>(Match() + kMatchTicksInPlay);
    switch (At<int32_t>(restart + kEventRestart)) {
      case kKickOff: return ticks < Ticks(settings_.kick_off_s);
      case kCornerKick: return ticks < Ticks(settings_.corner_kick_s);
      default: return false;
    }
  }

  // And his side has not come forward yet.
  bool BallHasJustChangedSides() {
    if (At<uint32_t>(Match() + kMatchTicksWithTheBall) >= Ticks(settings_.transition_s)) return false;
    const float way = float(At<int8_t>(team_ + kTeamWay)), ball = At<Vec3>(analysis_ + kAnalysisBallExpected).x;
    const uint32_t carrier = Carrier();
    int ahead = 0;
    for (uint32_t mate = side_ * kTeamSize; mate < uint32_t(side_ + 1) * kTeamSize; ++mate)
      ahead += mate != carrier && !(0 > (At<Vec3>(Motion(mate) + kMotionPosition).x - ball) * way);  // PES: a NaN counts as ahead
    return ahead < kPes.mates_ahead;
  }

  bool IsKeeperWhoWaitsForOpponents() {
    if (At<uint8_t>(team_ + kTeamHasBall) || At<int32_t>(team_ + kTeamPlaceKinds + me_ % kTeamSize * 4) != kGoalkeeper) return false;
    const uint32_t carrier = Carrier();
    return !IsPlayer(carrier) || SideOf(carrier) != side_;
  }

  // The others keep clear of him: he is steered by a pad, has the ball or is to get it.
  bool HasTheRightOfWay() {
    if (At<uint8_t>(team_ + kTeamUnknown_8C6C + me_ % kTeamSize)) return true;
    if (Call<bool>(s_, pes_fn_140479470, At<uint64_t>(Main() + kMainPads), me_)) return true;
    return Carrier() == me_ || At<uint32_t>(analysis_ + kAnalysisReceiver) == me_ || Receiver() == me_;
  }

  // --- Of whom he keeps clear

  int32_t ClearOfMatesInAttack(GivesWay gives_way) {
    const uint32_t carrier = Carrier(), has_it = IsPlayer(carrier) ? carrier : Receiver();
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = At<uint32_t>(team_ + kTeamMenByTask + nth * 4);
      if (!IsPlayer(mate) || TaskOf(me_) < TaskOf(mate)) break;
      if (gives_way == GivesWay::kToTheCarrier && mate != has_it) continue;
      if (const int32_t answer = ClearOf(mate, RoomWithTheBall(gives_way, settings_)); answer != kWayIsFree) return answer;
    }
    return kWayIsFree;
  }

  int32_t ClearOfMatesWhoGoForTheBall() {
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = At<uint32_t>(team_ + kTeamMenByTask + nth * 4);
      if (!IsPlayer(mate)) break;
      const int32_t order = At<int32_t>(team_ + kTeamOrders + mate % kTeamSize * 4);
      const bool goes_at_opponent = order == kOrderMatchUp || order == kOrder_3E;
      const bool gets_the_ball = mate == Receiver() || (!goes_at_opponent && IsAboutToTouchIt(mate));
      if (!goes_at_opponent && !gets_the_ball) continue;
      const GoesForIt how = gets_the_ball && !IsAfterASetPieceNearOwnGoal() ? HowHeGetsIt(mate) : GoesForIt::kAtTheOpponent;
      if (const int32_t answer = ClearOf(mate, RoomWithoutTheBall(how, settings_)); answer != kWayIsFree) return answer;
    }
    return kWayIsFree;
  }

  bool Does(uint64_t info, void (*kind_of_action)(PesState&)) { return Call<bool>(s_, kind_of_action, int(At<int8_t>(info + kInfoAction))); }
  static bool Has(uint64_t info, uint32_t flag) { return At<uint32_t>(info + kInfoFlags) & flag; }
  bool PlaysTheBall(uint64_t info) { return Does(info, pes_fn_140A6E150) || (Does(info, pes_fn_140A6E5E0) && !Has(info, kHasTakenItDown)); }  // kicks it or takes it down

  bool IsAboutToTouchIt(uint32_t mate) {
    const uint64_t info = Info(mate);
    const uint16_t touch = At<uint16_t>(info + kInfoTouchFrame);
    if (touch == 0 || touch < At<uint16_t>(info + kInfoActionFrame)) return false;
    return PlaysTheBall(info) || (Does(info, pes_fn_140A6E340) && !Has(info, kHasDoneAction8To10));
  }

  GoesForIt HowHeGetsIt(uint32_t mate) {
    const bool somebody_is_at_it = IsPlayer(Carrier()) || IsPlayer(At<uint32_t>(Team(side_ ^ 1) + kTeamReceiver));
    return !PlaysTheBall(Info(mate)) && somebody_is_at_it ? GoesForIt::kTowardsALooseBall : GoesForIt::kPlaysIt;
  }

  // The last to touch the ball passed it from a goal kick or the like, and it is still in his own box. INF, both numbers of the event.
  bool IsAfterASetPieceNearOwnGoal() {
    constexpr int kPass = 3;
    constexpr uint64_t kEventRestart = 0x1C, kEventPassKind = 0x40, kFieldOwnBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
    const auto is_one_of = [](int32_t kind, int32_t first) { return kind == first || kind == first + 1; };
    const uint64_t touch = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    if (At<int32_t>(touch) != kPass) return false;
    if (is_one_of(At<int32_t>(touch + kEventPassKind), 3)) return true;
    if (!is_one_of(At<int32_t>(touch + kEventRestart), 4)) return false;
    const Vec3& ball = At<Vec3>(analysis_ + kAnalysisBallExpected);
    return std::abs(ball.z) < FieldAt(kFieldBoxHalfWidth) && float(At<int8_t>(team_ + kTeamWay)) * ball.x < -FieldAt(kFieldOwnBoxLine);
  }

  // --- One mate

  int32_t ClearOf(uint32_t mate, const Room& room) {
    if (mate == me_ || DistanceTo(mate) > room.room + kPes.looks_ahead) return kWayIsFree;
    const Obstacle obstacle = ObstacleOf(mate, room);
    const int32_t answer = Call<int32_t>(s_, pes_fn_1405B98C0, verdict_, order_, AddressOf(obstacle), teams_, settings_at_);
    if (answer != kWayIsFree) At<Verdict>(verdict_).gives_way_to = mate;
    return answer;
  }

  float DistanceTo(uint32_t mate) const {
    const uint64_t list = int32_t(me_) < 22 ? kEachMan * uint64_t(int64_t(int32_t(me_))) : 0;  // from 22 on man 0's, as PES
    const uint64_t nearest = analysis_ + kAnalysisNearest + list;
    return std::sqrt(At<float>(nearest + SideOf(mate) * kEachSide + At<uint8_t>(nearest + kRanks + mate) * 8 + 4));
  }

  Obstacle ObstacleOf(uint32_t mate, const Room& room) {
    Obstacle o = {.who = mate, .whose_way = me_, .unknown_3C = true};
    const uint64_t motion = Motion(mate), info = Info(mate);
    const int posture = At<uint8_t>(info + kInfoPosture);
    const bool side_has_ball = At<uint8_t>(team_ + kTeamHasBall), is_receiver = side_has_ball && mate == Receiver();
    o.room = room.room;
    if (mate == Carrier()) {
      o.centre = KeeperHoldsTheBall() ? WhereHeWillBe(motion) : BallExpected();
      o.way = posture == kPostureStands ? At<float>(motion + kMotionFacing) : WayOfTheBall();
      o.room += kPes.more_around_the_ball;
      o.core = side_has_ball ? kPes.core_of_the_carrier : kPes.core_of_the_carrier_defending;
    } else if (is_receiver && LastTouchWasOurs()) {
      o.centre = BallExpected();
      o.way = WayOfTheBall();
      o.room += kPes.more_around_the_ball;
      o.core = room.core + kPes.more_core_ball_on_its_way;
    } else {
      o.centre = At<Vec3>(motion + kMotionPosition);
      o.way = At<float>(posture == kPostureStands ? motion + kMotionFacing : info + kInfoWayHeMoves);
      o.core = is_receiver ? room.core + kPes.more_core_receiver : 0;
    }
    o.centre.y = 0;
    o.reach = o.room;
    AddHisMovement(o, motion, posture);
    return o;
  }

  Vec3 WhereHeWillBe(uint64_t motion) {
    constexpr uint32_t kPartOfASecond = 6;
    const float ticks = float(Call<uint32_t>(s_, pes_fn_141E532E0) / kPartOfASecond);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &moves = At<Vec3>(motion + kMotionMovement);
    return {ticks * moves.x + at.x, ticks * moves.y + at.y, ticks * moves.z + at.z};
  }
  const Vec3& BallExpected() const { return At<Vec3>(analysis_ + kAnalysisBallExpected); }
  float WayOfTheBall() { return At<float>(Call<uint64_t>(s_, pes_fn_140A57710, At<uint64_t>(Main() + kMainBall))); }
  bool LastTouchWasOurs() const {
    const uint32_t last = At<uint32_t>(analysis_ + kAnalysisLastTouch);
    return IsPlayer(last) && SideOf(last) == side_;
  }

  void AddHisMovement(Obstacle& o, uint64_t motion, int posture) {
    constexpr float kSlowest_mPerS = 0.694444418f;  // 2.5 km/h: PES takes a slower man to stand
    Vec3 moves;
    const uint64_t moves_at = Call<uint64_t>(s_, pes_fn_140A6C990, motion, AddressOf(moves), kSlowest_mPerS / TicksPerSecond());
    o.movement = At<Vec3>(moves_at);
    const float squared = o.movement.z * o.movement.z + o.movement.x * o.movement.x;
    const bool hardly_moves = !(squared >= kPes.nothing);  // PES: a movement that is no number too
    o.stands = hardly_moves || posture == kPostureStands || posture == kPosture_5;
    if (hardly_moves) return;
    o.speed = std::sqrt(squared);
    o.runs_on = TicksPerSecond() * kPes.moves_on_s * o.speed;
  }

  PesState& s_;
  uint32_t me_;
  int side_;
  uint64_t teams_, analysis_, order_, verdict_, team_, settings_at_;
  Settings settings_;
};

// (verdict, his order, himself)
void KeepsClear(PesState& s) {
  const uint64_t verdict = s.gpr[RCX], order = s.gpr[RDX];
  const Himself& he = At<Himself>(s.gpr[R8]);
  At<Verdict>(verdict).gives_way_to = kNobody;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const bool plays = At<int32_t>(match + kMatchPlay) == kInPlay && IsPlayer(he.player) && At<uint8_t>(match + kMatchOnPitch + he.player);
  s.gpr[RAX] = uint32_t(plays ? KeepingClear(s, he, order, verdict).Decide() : kWayIsFree);
}

}  // namespace

PES_REPLACE_ANSWERS(1405BC1F0, KeepsClear, 4, {s.gpr[RCX], sizeof(Verdict)}, {s.gpr[RDX], kOrderBytes})
