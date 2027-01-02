// Between PES's match and long_mate.hpp (0x1421240B0, the long ball's receiver) and break_off.hpp (0x142110840).
#include <cstdint>

#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "break_off.hpp"
#include "long_mate.hpp"

#define PES_FUNCTIONS(X) X(142118D20) X(142118C90) X(140A638C0) X(140474C40) X(140A8F860) X(140A6C780) X(14046F230) X(14043A020) X(140A714E0) \
  X(140481B00) X(140587E70) X(140A4E250) X(1421085B0) X(141587AA0) X(14063CD90) X(1421B7D40) X(140A489F0) X(140A48910) X(140A40BD0) X(140A60360)  \
  X(14069A3E0) X(140A6E340) X(140A6E070) X(140A3E5D0) X(14211EF20) X(142119DF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;
using pes::CallFromPesFrame;
using pes::long_mate::Numbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrameLongBall = 0x228, kFrameBreakOff = 0x48;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kMatchOnThePitch = 0x1748, kTeamHeading = 0x250, kTeamCalls = 0x28C, kTeamCallStride = 64, kTeamPositions = 0x4C00;
constexpr uint64_t kViewUnknown31C1 = 0x31C1, kTeamsEvents = 0xE0, kBrainPressure = 0x2210;
constexpr uint64_t kAnalysisNearest = 0x22E4C, kNearestOfOneMan = 200, kNearestOfOneSide = 0x58, kAnalysisTheirLine = 60, kAnalysisLineStride = 20;
constexpr int kRunMoveA = 30, kCalledRun = 7, kPlanSix = 6;

struct Lane {
  Vec3 from;
  float bearing, length, angle, width;
};

class Receiver : Man {
 public:
  Receiver(PesState& s, const Thought& t, uint32_t man)
      : Man(s, t), man_(man), side_(uint32_t(SideOf(Me()))), match_(At<uint64_t>(Main() + kMainMatch)), mine_(Motion(Me())), his_(Motion(man)),
        team_(Team(int(side_))), target_(PlaceIn(man, TicksIn(1))) {
    float bearing = 0;
    bearing_ = At<float>(Call<uint64_t>(s_, pes_fn_140474C40, AddressOf(senses_.ball), AddressOf(bearing), AddressOf(target_)));
    distance_ = Call<float>(s_, pes_fn_140A8F860, AddressOf(senses_.ball), AddressOf(target_));
    along_ = std::fabs(senses_.ball.x - target_.x), across_ = std::fabs(senses_.ball.z - target_.z);
  }

  bool CanBeGotTo() { return Call<int32_t>(s_, pes_fn_142118D20, view_ + kViewPasses, Nth(man_)) == kCanGetIt; }
  bool IsAGoalkeeper() { return Call<bool>(s_, pes_fn_140A638C0, teams_, man_); }

  float CarrierAcross() const { return At<Vec3>(mine_ + kMotionPosition).z; }
  float TargetAcross() const { return target_.z; }
  float HalfLength() const { return FieldAt(kFieldHalfLength); }
  float HalfWidth() const { return FieldAt(kFieldHalfLength + 4); }
  float GoalAreaHalfWidth() const { return FieldAt(kFieldGoalAreaHalfWidth); }
  float DistanceFromTheBall() const { return distance_; }
  float AcrossFromTheBall() const { return across_; }
  float AheadOfTheBallAlongThePitch() const { return along_; }

  // PES asks both of these of the man the ball is for, not of the one who has it.
  float HisKmh() { return Call<float>(s_, pes_fn_140477130, his_); }
  float DegreesHeRunsFromTheAttack() {
    constexpr float kSlowest_mPerS = 0.6944444179534912f;  // 2.5 km/h as PES has it (2.5f / 3.6f is one step above)
    const float heading = At<float>(team_ + kTeamHeading);
    const float slowest = kSlowest_mPerS / Call<float>(s_, pes_fn_141E532D0);
    Vec3 way{};
    float bearing = 0;
    const uint64_t runs = Call<uint64_t>(s_, pes_fn_140A6C780, his_, AddressOf(way), slowest);
    return Call<float>(s_, pes_fn_14043A020, heading, Call<uint64_t>(s_, pes_fn_14046F230, runs, AddressOf(bearing)));
  }

  // PES goes through the other side as it ranks them by the goal; the goalkeeper's test takes the place in that ranking for the man's number.
  void FindTheOpponentBeyond(float across_m) {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint64_t team = Team(int(other));
    beyond_ = kNobody;
    for (int rank = 0; rank < kTeamSize; ++rank) {
      const uint64_t ranking = Call<uint64_t>(s_, pes_fn_140A714E0, analysis_, Way());
      const uint32_t man = At<uint32_t>(ranking + (other < 2 ? uint64_t(other * kTeamSize + rank) * 8 : 0));
      if (man >= kPlayers) return;
      if (!At<uint8_t>(match_ + kMatchOnThePitch + man)) continue;
      if (!At<int32_t>(team + kTeamPositions + 4 * rank)) continue;
      const uint64_t motion = Motion(man);
      const Vec3& at = At<Vec3>(motion + kMotionPosition);
      if (he_.forward * target_.x > he_.forward * at.x) continue;
      if (std::fabs(target_.z - at.z) > across_m) continue;
      beyond_ = man;
      return;
    }
  }
  bool AsksNothingOfTheOpponentBeyond() const { return At<uint8_t>(view_ + kViewUnknown31C1) != 0; }  // OPEN what the byte means
  bool IsTheOpponentBeyondFartherUpBy(float metres) {
    if (beyond_ >= kPlayers) return false;
    const uint64_t motion = Motion(beyond_);
    return he_.forward * At<Vec3>(motion + kMotionPosition).x > he_.forward * target_.x + metres;
  }
  float DegreesFromTheWayOfTheAttack() { return std::abs(pes::TurnFromTo(At<float>(team_ + kTeamHeading), bearing_)); }
  float DegreesFromWhereTheCarrierFaces() const { return std::abs(pes::TurnFromTo(senses_.facing, bearing_)); }

  bool IsBeyondTheirLine() const {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const float line = At<float>(analysis_ + kAnalysisTheirLine + kAnalysisLineStride * other);  // INF what line
    return !(he_.forward * line >= he_.forward * At<Vec3>(his_ + kMotionPosition).x);
  }
  bool IsNotFartherUpThanTheCarrierBy(float metres) const {
    return he_.forward * At<Vec3>(mine_ + kMotionPosition).x + metres > he_.forward * At<Vec3>(his_ + kMotionPosition).x;
  }
  float RankedSquaredFromTheGoal() { return Call<float>(s_, pes_fn_140587E70, analysis_, Way(), man_); }

  bool IsOnTheCalledRun() const {
    return uint32_t(At<int32_t>(his_ + kMotionAction) - kRunMoveA) <= 1 && At<int32_t>(team_ + Nth(man_) * kTeamCallStride + kTeamCalls) == kCalledRun;
  }
  bool IsThePlanSix() const { return plans_.chosen == kPlanSix; }
  float SquaredToHisNearestMate() const {
    return At<float>(analysis_ + kAnalysisNearest + man_ * kNearestOfOneMan + side_ * kNearestOfOneSide + 4);
  }
  int OpponentsAround(float metres) {
    return Call<uint8_t>(s_, pes_fn_140A4E250, teams_, man_, metres, uint8_t(ticks_ >> 2));
  }
  bool AttacksThroughTheCentre() const { return he_.attacking_area == 1; }

  bool IsTheWayOutFree(const Numbers& n) {
    Found found;
    Call(s_, pes_fn_1421085B0, AddressOf(found.count));
    found.looked_at = 0xFF;
    Call(s_, pes_fn_141587AA0, AddressOf(found.count));
    float bearing = bearing_;
    if (0 > bearing) bearing += 360.f;
    else if (bearing >= 360.f) bearing -= 360.f;
    const Lane lane{senses_.ball, bearing, n.lane_length_m, n.lane_angle_deg, n.lane_width_m};
    const uint32_t ticks = TicksIn(n.lane_ahead_s);
    const uint32_t other = he_.side <= 1 ? uint32_t(he_.side == 0) : 0;
    Call(s_, pes_fn_14063CD90, AddressOf(found), teams_, Me(), other, AddressOf(lane), 0, ticks, 0, uint32_t(0xFFFFFFFF));
    return Call<uint32_t>(s_, pes_fn_1421B7D40, AddressOf(found.count)) == 0;
  }

 private:
  const uint32_t man_, side_;
  const uint64_t match_, mine_, his_, team_;
  const Vec3 target_;
  float bearing_ = 0, distance_ = 0, along_ = 0, across_ = 0;
  uint32_t beyond_ = kNobody;
};

constexpr uint64_t kBrainMe = 0x1C, kBrainSide = 0x24, kBrainPlaceThen = 0xB8, kBrainWaitsForRoom = 0xE6, kBrainPasses = 0xC58,
                   kBrainUnknown32AD = 0x32AD, kBrainThoughts = 0x3E20, kBrainPlaceNow = 0x41D4, kBrainChoice = 0x41E0;
constexpr int kLevelTwo = 2, kMoveByte = 1;

struct Chosen {  // INF, what PES keeps ready for a choice
  int32_t act, unknown_04, receiver, how;
};

// The man on the ball who has decided what to do and has not done it yet.
class Kicker {
 public:
  Kicker(PesState& s, uint64_t brain, const Thought& t)
      : s_(s), brain_(brain), events_(At<uint64_t>(t.teams + kTeamsEvents)),
        team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(brain + kBrainSide))),
        info_(Call<uint64_t>(s, pes_fn_140A489F0, Main(), At<uint32_t>(brain + kBrainMe))),
        move_(Call<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(brain + kBrainMe))) {}

  bool IsTheLevelTwoOrAbove() {  // INF: 0x140A60360 of the team's level
    uint64_t spare = 0;
    return Call<bool>(s_, pes_fn_140A60360, Call<uint64_t>(s_, pes_fn_140A40BD0, team_, AddressOf(spare)), kLevelTwo);
  }
  bool WaitsForRoom() const { return At<uint8_t>(brain_ + kBrainWaitsForRoom) != 0; }  // INF
  bool HasRoom() { return At<Pressed>(Call<uint64_t>(s_, pes_fn_14069A3E0, brain_ + kBrainPressure, uint32_t(0xFF))).room > 0; }
  bool HasChosenWhatIsNeverBrokenOff() const {
    constexpr uint32_t kNeverBrokenOff = 0x1C02800;  // the choices 11, 13, 22, 23, 24
    return uint32_t(Choice()) <= 24 && (kNeverBrokenOff >> Choice() & 1);
  }
  bool IsKicking() { return Call<bool>(s_, pes_fn_140A6E340, MoveKind()); }
  bool HasTimeToStop(float seconds) {
    const uint32_t contact = At<uint16_t>(move_ + 0x1C), now = At<uint16_t>(move_ + 0x1A);
    if (contact == 0 || contact <= now) return false;
    const uint32_t least = uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + 0.5f));
    return contact - now > least;
  }
  bool IsInAKickingMove() { return Call<bool>(s_, pes_fn_140A6E340, At<int32_t>(info_ + 0x14)); }
  bool HasThePlaceMoved(float squared) {
    return Call<float>(s_, pes_fn_140A8F890, brain_ + kBrainPlaceNow, brain_ + kBrainPlaceThen) > squared;
  }
  bool IsHisMoveOneToStop() { return Call<bool>(s_, pes_fn_140A6E070, MoveKind()); }  // OPEN which moves
  bool HasSomethingElseHappened() {  // INF: the last event of kind 7 is not 0x37
    constexpr int kInfoWhat = 0x20, kWhatExempt = 0x19, kEventKind = 7, kEventExpected = 0x37;
    if (At<int32_t>(info_ + kInfoWhat) == kWhatExempt) return false;
    return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A3E5D0, events_, kEventKind, 0)) != kEventExpected;
  }
  bool HasChosenOneWithoutItsMark() const { return Choice() == 1 && At<uint8_t>(brain_ + kBrainUnknown32AD) == 0; }  // OPEN the byte
  bool IsTheChoiceWithNoPlan() const { return Choice() >= 25; }
  bool StillMeansAPassToFeet() {
    const uint64_t kept = Call<uint64_t>(s_, pes_fn_14211EF20, brain_ + kBrainThoughts, Choice());
    if (!Call<bool>(s_, pes_fn_142119DF0, kept)) return false;
    const Chosen& chosen = At<Chosen>(kept);
    if (chosen.act != kPass || uint32_t(chosen.receiver) >= kPlayers || chosen.how != kToFeet) return false;
    nth_ = chosen.receiver % kTeamSize;
    return true;
  }
  bool CanHisManBeGotTo() {
    if (Call<int32_t>(s_, pes_fn_142118D20, brain_ + kBrainPasses, nth_) != kCanGetIt) return false;
    pass_ = &At<PassTo>(Call<uint64_t>(s_, pes_fn_142118C90, brain_ + kBrainPasses, nth_));
    return true;
  }
  int Openness() const { return pass_->openness; }
  bool WantsAnOpenMan() const { return Choice() == 4 || Choice() == 6 || Choice() == 10; }
  float PassDifficulty() const { return pass_->difficulty; }

 private:
  int32_t Choice() const { return At<int32_t>(brain_ + kBrainChoice); }
  int32_t MoveKind() const { return At<int8_t>(move_ + kMoveByte); }

  PesState& s_;
  const uint64_t brain_, events_, team_, info_, move_;
  uint32_t nth_ = 0;
  const PassTo* pass_ = nullptr;
};

// (the man, what the man on the ball knows, the other kind, keep to the team's Attacking Area)
void MayHeGetALongBall(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RCX]);
  const bool other_kind = uint8_t(s.gpr[R8]) != 0, area = uint8_t(s.gpr[R9]) != 0;
  const uint64_t thought = s.gpr[RDX], entry = s.gpr[RSP];
  if (man >= kPlayers) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RSP] = entry - kFrameLongBall;
  Receiver he(s, At<Thought>(thought), man);
  const bool may = pes::long_mate::MayGetALongBall(he, {}, other_kind, area);
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

// (the thinking of the man on the ball, what he knows)
void ReasonToBreakOff(PesState& s) {
  const uint64_t brain = s.gpr[RCX], thought = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrameBreakOff;
  Kicker he(s, brain, At<Thought>(thought));
  const bool reason = pes::long_mate::FindsAReasonToBreakOff(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = reason;
}

}  // namespace

PES_REPLACE_ANSWERS(1421240B0, MayHeGetALongBall, 1)
PES_REPLACE_ANSWERS(142110840, ReasonToBreakOff, 1)
