// Between PES's match and checks.hpp: the mate of a long ball (0x142128A20), how to give it to a mate (0x142124FC0) and
// whether a pass is too awkward to kick (0x14063E3A0).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "checks.hpp"

#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A10) X(140A48A30) X(1421240B0) X(1421225E0) X(14063D8A0) X(140A8F890) X(140477130) X(141E532D0) X(141E532E0) X(140458740)          \
  X(14043A0A0) X(142118C90) X(140A48910) X(140474C40) X(140A6E300) X(1404C8EA0) X(140481B00) X(14069A3E0) X(140A4E720) X(140A57650) X(1404C8DC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::kick::kBearingLists;
using pes::kick::kNearLists;
using pes::kick::NearTo;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kLongBallFrame = 0x88, kHowFrame = 0x48, kAwkwardFrame = 0x108;  // PES's stack below its caller's
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C, kMotionVelocity = 0x574, kActionMotion = 0x01;
constexpr uint64_t kTeamAttackBearing = 0x250, kTeamUnknownB8A2 = 0xB8A2, kViewUnknown31C1 = 0x31C1, kPlayState = 0x116C;
constexpr uint64_t kTeamsAnalysis = 0x18, kSensesBall = 0x40, kSensesMeets = 0x6E;

class LongBall {
 public:
  LongBall(PesState& s, uint64_t t_at, uint8_t first, uint8_t third)
      : s_(s), t_at_(t_at), t_(At<Thought>(t_at)), first_(first), third_(third), side_(uint32_t(t_.he->side)) {}

  void Look() {
    CallFromPesFrame(s_, pes_fn_140A48A10, Main(), t_.he->player);  // PES asks and does not use it
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
  }
  uint32_t Side() const { return side_; }
  bool PassesTheTests(uint32_t mate) {
    const uint8_t unasked = At<uint8_t>(t_.view + kViewUnknown31C1) == 0 ? uint8_t(At<uint8_t>(team_ + kTeamUnknownB8A2) == 0) : uint8_t(0);
    return CallFromPesFrame<bool>(s_, pes_fn_1421240B0, t_at_, mate, first_, unasked, third_);
  }
  bool PassesTheSecondTest(uint32_t mate) { return CallFromPesFrame<bool>(s_, pes_fn_1421225E0, t_at_, mate); }
  void FindHim(uint32_t mate) { Motion(mate); }
  float HigherThan(uint32_t mate, uint32_t best) {
    const uint64_t his = Motion(mate);
    const float forward = t_.he->forward;
    const float mine = forward * At<Vec3>(his + kMotionAt).x;
    const uint64_t other = Motion(best);
    return mine - forward * At<Vec3>(other + kMotionAt).x;
  }
  int Attribute(uint32_t player, int which) { return CallFromPesFrame<uint8_t>(s_, pes_fn_14063D8A0, t_.teams, player, which); }

 private:
  uint64_t Motion(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }

  PesState& s_;
  const uint64_t t_at_;
  const Thought& t_;
  const uint8_t first_, third_;  // handed on to the first test (OPEN)
  const uint32_t side_;
  uint64_t team_ = 0;
};

class Mate {
 public:
  Mate(PesState& s, uint64_t t_at) : s_(s), t_(At<Thought>(t_at)), me_(uint32_t(t_.he->player)) {}

  uint32_t Me() const { return me_; }
  void LookAt(uint32_t mate) {
    const uint32_t side = me_ >= kTeamSize && me_ < kPlayers;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), mate);
  }
  float SquaredDistanceFromTheBall() {
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, AddressOf(*t_.senses) + kSensesBall, motion_ + kMotionAt);
  }
  float HisSpeed() { return CallFromPesFrame<float>(s_, pes_fn_140477130, motion_); }
  float HisRunOffTheAttack(float moving_mps) {
    const float attack = At<float>(team_ + kTeamAttackBearing);
    const float a_frame = moving_mps / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    const float run = CallFromPesFrame<float>(s_, pes_fn_140458740, motion_, a_frame);
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, attack, run));
  }
  int OpennessToHisFeet(uint32_t mate) {
    return At<PassTo>(CallFromPesFrame<uint64_t>(s_, pes_fn_142118C90, t_.view + kViewPasses, mate % kTeamSize)).openness;
  }

 private:
  PesState& s_;
  const Thought& t_;
  const uint32_t me_;
  uint64_t team_ = 0, motion_ = 0;
};

class Kick {
 public:
  Kick(PesState& s, uint64_t entry)
      : s_(s), teams_(s.gpr[RCX]), me_(uint32_t(s.gpr[RDX])), receiver_(uint32_t(s.gpr[R8])), senses_(At<uint64_t>(entry + 0x28)),
        view_(At<uint64_t>(entry + 0x30)), side_(me_ >= kTeamSize && me_ < kPlayers), analysis_(At<uint64_t>(teams_ + kTeamsAnalysis)) {}

  void LookAtThem() {
    play_ = At<uint64_t>(Main() + kMainMatch);
    ball_ = At<uint64_t>(Main() + kMainBall);
    mine_ = Motion(me_);
    his_ = Motion(receiver_);
    action_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), me_);
  }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  // Where the receiver will be: the direction to it from the ball, and the squared distance.
  float AimWhereHeWillBe(uint32_t ticks, float& direction) {
    const float t = float(ticks);
    const Vec3& at = At<Vec3>(his_ + kMotionAt);
    const Vec3& velocity = At<Vec3>(his_ + kMotionVelocity);
    Vec3 then;
    then.y = t * velocity.y + at.y;
    then.x = t * velocity.x + at.x;
    then.z = t * velocity.z + at.z;
    CallFromPesFrame(s_, pes_fn_140474C40, senses_ + kSensesBall, AddressOf(direction), AddressOf(then));
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, senses_ + kSensesBall, AddressOf(then));
  }
  float Facing() const { return At<float>(mine_ + kMotionFacing); }
  uint32_t NearestOpponent() const {
    const NearTo& near = At<NearTo>(analysis_ + kNearLists + (int32_t(me_) < kPlayers ? int64_t(int32_t(me_)) * int64_t(sizeof(NearTo)) : 0));
    return near.others[side_ ^ 1u][0].player;
  }
  bool IsAskedHere() {
    return At<int32_t>(play_ + kPlayState) == 1 && At<uint8_t>(senses_ + kSensesMeets) == 0 &&
           !CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int32_t(At<int8_t>(action_ + kActionMotion)));
  }
  float SquaredDistanceTo(uint32_t opponent) { return CallFromPesFrame<float>(s_, pes_fn_1404C8EA0, analysis_, me_, opponent); }
  float OffTheLine(const float& direction, uint32_t opponent) {
    const uint64_t motion = Motion(opponent);
    float bearing;
    CallFromPesFrame(s_, pes_fn_140474C40, senses_ + kSensesBall, AddressOf(bearing), motion + kMotionAt);
    return CallFromPesFrame<float>(s_, pes_fn_140481B00, AddressOf(direction), bearing);
  }
  int Room() { return At<Pressed>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, view_ + kViewPressure, uint32_t(0xFF))).room; }
  bool SomethingIsInTheWay(float direction, const pes::pass_checks::AwkwardNumbers& n) {
    const uint8_t ticks = uint8_t(TicksPerSecond() / n.sixth);
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, teams_, me_, direction, n.way_deg, n.way_m, ticks, uint8_t(0), 0.f);
  }
  float BallSpeedSoon(uint32_t part) {
    const uint32_t frames = TicksPerSecond() / part;
    const float a_frame = CallFromPesFrame<float>(s_, pes_fn_140A57650, ball_, frames);
    return CallFromPesFrame<float>(s_, pes_fn_1404C8DC0, a_frame);
  }
  uint8_t MyAttribute(int which) { return CallFromPesFrame<uint8_t>(s_, pes_fn_14063D8A0, teams_, me_, which); }

 private:
  uint64_t Motion(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t me_, receiver_;
  const uint64_t senses_, view_;
  const uint32_t side_;
  const uint64_t analysis_;
  uint64_t play_ = 0, ball_ = 0, mine_ = 0, his_ = 0, action_ = 0;
};

// (what every thought is given, a flag, whether the second test is asked, a flag) -> the mate, 255: none
void FindAMateForALongBall(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const bool second = uint8_t(s.gpr[R8]) != 0;
  LongBall he(s, s.gpr[RCX], uint8_t(s.gpr[RDX]), uint8_t(s.gpr[R9]));
  s.gpr[RSP] = entry - kLongBallFrame;
  he.Look();
  s.gpr[RAX] = pes::pass_checks::LongBallMate(he, {}, second);
  s.gpr[RSP] = entry;
}

// (the thought, the mate, what every thought is given) -> how
void HowToPassToHim(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t mate = uint32_t(s.gpr[RDX]);
  Mate he(s, s.gpr[R8]);
  s.gpr[RSP] = entry - kHowFrame;
  s.gpr[RAX] = uint32_t(pes::pass_checks::HowToGiveIt(he, {}, mate));
  s.gpr[RSP] = entry;
}

// (the teams, he, the receiver, how, his senses, his view) -> no pass like that
void IsThePassTooAwkward(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int how = int(uint32_t(s.gpr[R9]));
  Kick he(s, entry);
  s.gpr[RSP] = entry - kAwkwardFrame;
  s.gpr[RAX] = pes::pass_checks::IsTooAwkwardToKick(he, {}, how);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(142128A20, FindAMateForALongBall, 4)
PES_REPLACE_ANSWERS(142124FC0, HowToPassToHim, 4)
PES_REPLACE_ANSWERS(14063E3A0, IsThePassTooAwkward, 1)
