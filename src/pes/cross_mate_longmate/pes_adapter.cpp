// Between PES's match and cross_mate.hpp: the man for a cross (0x142125AB0) and whether one may get it (0x142123290).
#include <cstdint>

#include <cmath>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "cross_mate.hpp"

#define PES_FUNCTIONS(X) X(140A92D40) X(140481B00) X(14063C560) X(140698CC0) X(140698D10) X(142118D20) X(142118C90) X(1421085B0) X(141587AA0) \
  X(14063D1C0) X(1421B7D40) X(14063E9F0) X(14063D8A0) X(142123290) X(140A489F0) X(1406996F0) X(140699820) X(1406997A0) X(140699710)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;
using pes::CallFromPesFrame;
using pes::cross_mate::Numbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrameMay = 0x318, kFrameMan = 0x48;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kTeamHeading = 0x250, kAnalysisNearest = 0x22E4C, kNearestOfOneMan = 200, kNearestOfOneSide = 0x58;
constexpr int kHeight = 0x31;  // of the listed values
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

struct Nearest {
  uint32_t player;
  float squared_distance;
};
struct Lane {
  Vec3 from;
  float bearing, length, angle, width;
};

// One man who might get the cross.
class Receiver : Man {
 public:
  Receiver(PesState& s, const Thought& t, uint32_t man)
      : Man(s, t, NoTickRate{}), man_(man), side_(uint32_t(SideOf(Me()))), team_(Team(int(side_))), at_(PlaceFrom(HisMotion(), 0)) {}

  bool CanBeGotTo() { return Call<int32_t>(s_, pes_fn_142118D20, view_ + kViewPasses, Nth(man_)) == kCanGetIt; }
  float DegreesFromTheWayOfTheAttack() {
    const Vec3& ball = senses_.ball;
    bearing_ = 0;
    if (at_.x != ball.x || at_.z != ball.z) {
      bearing_ = Call<float>(s_, pes_fn_140A92D40, at_.x - ball.x, at_.z - ball.z);
      if (0 > bearing_) bearing_ += kTwoPi;
      bearing_ *= kDegreesPerRadian;
    }
    return std::abs(pes::TurnFromTo(At<float>(team_ + kTeamHeading), bearing_));
  }
  float SquaredFromTheBall() const { return Squared(senses_.ball.x - at_.x, senses_.ball.z - at_.z); }
  float PassDifficulty() { return At<PassTo>(Call<uint64_t>(s_, pes_fn_142118C90, view_ + kViewPasses, Nth(man_))).difficulty; }
  float DegreesFromWhereTheCarrierFaces() { return Call<float>(s_, pes_fn_140481B00, AddressOf(senses_.facing), bearing_); }
  // PES's goal view of him from where he is, which its four questions then read.
  void LookAtTheGoal() {
    constexpr uint64_t kViewOwnGoal = 0x10C;  // INF
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint64_t record = analysis_ + kAnalysisNearest + (int32_t(man_) < int32_t(kPlayers) ? uint64_t(int64_t(int32_t(man_))) * kNearestOfOneMan : 0);
    opponent_ = &At<Nearest>(record + (other < 2 ? other * kNearestOfOneSide : 0));
    Call(s_, pes_fn_140698CC0, AddressOf(seen_));
    Call(s_, pes_fn_14063C560, AddressOf(player_), teams_, man_);
    Call(s_, pes_fn_140698D10, AddressOf(seen_), teams_, AddressOf(player_), AddressOf(at_), view_ + kViewOwnGoal, 0);
  }
  bool IsAtTheGoal() { return Call<bool>(s_, pes_fn_1406996F0, AddressOf(seen_)); }
  bool IsCloseToTheGoal() { return Call<bool>(s_, pes_fn_140699820, AddressOf(seen_)); }
  bool IsInRangeOfTheGoal() { return Call<bool>(s_, pes_fn_1406997A0, AddressOf(seen_)); }
  bool IsInFrontOfTheGoal() { return Call<bool>(s_, pes_fn_140699710, AddressOf(seen_)); }
  bool IsTheNearestOpponentFartherThan(float squared) const { return opponent_->player < kPlayers && opponent_->squared_distance > squared; }
  bool IsTheLaneToTheGoalFreeFor(const Numbers& n) {
    Found found;
    Call(s_, pes_fn_1421085B0, AddressOf(found.count));
    found.looked_at = 0xFF;
    Call(s_, pes_fn_141587AA0, AddressOf(found.count));
    const float half = FieldAt(kFieldHalfLength);
    const Vec3 goal{int8_t(int32_t(he_.forward)) == 1 ? half : -half, 0, 0};
    const Vec3 from = at_;
    ticks_s_ = Call<float>(s_, pes_fn_141E532D0);
    const uint32_t ticks = TicksIn(n.lane_ahead_s);
    Call(s_, pes_fn_14063D1C0, AddressOf(found), teams_, Me(), side_, AddressOf(from), AddressOf(goal), n.lane_length_m, n.lane_width_m,
         uint8_t{0}, ticks, uint8_t{0}, uint32_t(0xFFFFFFFF));
    if (Call<uint32_t>(s_, pes_fn_1421B7D40, AddressOf(found.count)) == 0) return true;
    Call(s_, pes_fn_14063E9F0, AddressOf(found));
    const float nearest = float(uint32_t(int64_t(found.man[0].squared_distance)));
    return nearest > n.lane_free_for_m * n.lane_free_for_m;
  }

 private:
  // PES asks for the motion of the man on the ball first and for this man's thought after his motion, and reads neither.
  uint64_t HisMotion() {
    Motion(Me());
    const uint64_t motion = Motion(man_);
    Call(s_, pes_fn_140A489F0, Main(), man_);
    return motion;
  }

  const uint32_t man_, side_;
  const uint64_t team_;
  const Vec3 at_;
  float bearing_ = 0;
  const Nearest* opponent_ = nullptr;
  struct alignas(16) {
    uint8_t bytes[0x60];
  } player_;
  struct alignas(16) {
    uint8_t unknown_000[0x16C];
    Goal goal;
  } seen_;
};

class CrossersMates : Man {
 public:
  // PES looks up the man on the ball and the two teams at the start, and reads nothing of them.
  CrossersMates(PesState& s, uint64_t thought, uint8_t flag) : Man(s, At<Thought>(thought), NoTickRate{}), thought_(thought), flag_(flag) {
    const int side = SideOf(Me());
    Motion(Me());
    Team(side);
    Team(side ^ 1);
  }
  uint32_t MateAt(int nth) const { return Mate(nth); }
  bool IsTheCarrier(uint32_t man) const { return man == Me(); }
  // PES passes a flag on that 0x142123290 never reads.
  bool MayGetACross(uint32_t man) { return Call<bool>(s_, pes_fn_142123290, man, thought_, flag_); }
  uint8_t Height(uint32_t man) { return Call<uint8_t>(s_, pes_fn_14063D8A0, teams_, man, kHeight); }

 private:
  const uint64_t thought_;
  const uint8_t flag_;
};

// (the man, what the man on the ball knows)
void MayHeGetACross(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RCX]);
  const uint64_t thought = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrameMay;
  Receiver he(s, At<Thought>(thought), man);
  const bool may = pes::cross_mate::MayGetACross(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = may;
}

// (what the man on the ball knows, a flag)
void ManForTheCross(PesState& s) {
  const uint64_t thought = s.gpr[RCX], entry = s.gpr[RSP];
  const uint8_t flag = uint8_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrameMan;
  CrossersMates mates(s, thought, flag);
  const uint32_t man = pes::cross_mate::ManForTheCross(mates);
  s.gpr[RSP] = entry, s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(142123290, MayHeGetACross, 1)
PES_REPLACE_ANSWERS(142125AB0, ManForTheCross, 4)
