// Between PES's match and let_go.hpp (0x140506BA0).
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "let_go.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A489F0) X(140A71520) X(140A71540) X(141E532D0) X(141E532E0) X(140481B00) X(14043A0A0)     \
  X(140A6E450) X(140A75BE0) X(140A3E190) X(140A6CF70) X(140A57650) X(14042D470) X(140A92D40) X(14124DAD0) X(140A6D400) X(140A57710)     \
  X(140A4F720) X(1406B0ED0) X(1406B1C70) X(140477130) X(140A756F0) X(14043C430)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x178;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kTurnPlayer = 0x04, kTurnMatch = 0x38, kMatchAnalysis = 0x18, kMatchScene = 0xE0;
constexpr uint64_t kAnalysisFromTheBall = 0x247D4;  // a bearing for each man
constexpr uint64_t kAnalysisReach = 0x24840, kReachBytes = 88;  // for each side; the float at +4 is in frames (INF)
constexpr uint64_t kTeamEnd = 0x254;                // INF
constexpr uint64_t kActionMotion = 0x01, kActionTurning = 0x18;
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C, kMotionVelocity = 0x574;
constexpr uint64_t kSceneKind = 0x04, kSceneState = 0x1C;
constexpr int kLettingItGo = 67;  // the action that is this already

struct Flat {
  float x, z;
};

class Keeper {
 public:
  Keeper(PesState& s, uint64_t turn)
      : s_(s), turn_(turn), me_(At<uint32_t>(turn + kTurnPlayer)), side_(me_ >= kTeamSize && me_ < kPlayers), other_(side_ < 2 ? side_ ^ 1 : 0),
        match_(At<uint64_t>(turn + kTurnMatch)), analysis_(At<uint64_t>(match_ + kMatchAnalysis)) {}

  void LookAtHimself() {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    end_ = At<uint8_t>(team + kTeamEnd);
    way_out_ = CallFromPesFrame<float>(s_, pes_fn_140A71520, analysis_, uint32_t(end_));
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), me_);
    action_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), me_);
  }
  float WayOut() const { return way_out_; }
  bool IsAlreadyLettingItGo() const { return At<uint8_t>(action_ + kActionMotion) == kLettingItGo; }
  float FromTheBall() const { return At<float>(analysis_ + kAnalysisFromTheBall + int64_t(int32_t(me_)) * 4); }
  int Seconds(float s) { return int32_t(int64_t(Fps() * s + 0.5f)); }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  float OffHisFacing(float bearing) { return CallFromPesFrame<float>(s_, pes_fn_140481B00, motion_ + kMotionFacing, bearing); }
  float Apart(float from, float to) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to)); }
  bool CannotAct() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E450, int32_t(At<int8_t>(action_ + kActionMotion))); }
  int MotionKind() { return CallFromPesFrame<int>(s_, pes_fn_140A75BE0, motion_); }
  void LookAtTheScene() {
    // PES asks for the ticks of a second when the scene's kind is not 2 and does nothing with them
    if (At<int32_t>(Scene() + kSceneKind) != 2) TicksPerSecond();
  }
  int SceneState() { return At<int32_t>(Scene() + kSceneState); }

  const Vec3& Place() const { return At<Vec3>(motion_ + kMotionAt); }
  float HalfLength() const { return FieldAt(0x00); }
  float PostAcross() const { return FieldAt(0x08); }
  float BarHeight() const { return FieldAt(0x0C); }
  float AreaDepthLine() const { return FieldAt(0x10); }
  float AreaHalfWidth() const { return FieldAt(0x14); }
  float OverTheBar() const { return FieldAt(0x3C); }  // OPEN: what PES adds above the bar
  float PostRadius() const { return FieldAt(0x40); }  // INF

  // Where the ball is in so many frames; it is kept for the questions about this frame.
  Vec3 LookAhead(uint8_t frames) {
    ball_ = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, Ball(), uint32_t(frames)));
    return ball_;
  }
  Flat HimIn(uint8_t frames) {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), me_);
    const Vec3& at = At<Vec3>(motion + kMotionAt);
    const Vec3& velocity = At<Vec3>(motion + kMotionVelocity);
    const float ticks = float(int(frames));
    return {ticks * velocity.x + at.x, ticks * velocity.z + at.z};
  }
  float BallSpeed() {
    const float a_frame = CallFromPesFrame<float>(s_, pes_fn_140A57650, Ball(), 0);
    return CallFromPesFrame<float>(s_, pes_fn_14042D470, a_frame);
  }
  float Atan2(float x, float z) { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }
  uint8_t Ability() {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), me_);
    return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14124DAD0, record) + 0x31);
  }
  float Scaled(float ability) { return CallFromPesFrame<float>(s_, pes_fn_140A6D400, 11, ability); }
  float AngleOffTheGoal() {
    const float into = CallFromPesFrame<float>(s_, pes_fn_140A71540, analysis_, uint32_t(uint8_t(0 - end_)));
    const uint64_t flight = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57710, Ball());
    return Apart(into + 180.f, At<float>(flight));
  }
  bool SomebodyReaches(float metres) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4F720, match_, AddressOf(ball_), other_, metres, uint8_t(0), uint16_t(0));
  }
  uint32_t FramesTheyNeed() const { return Need(other_); }
  uint32_t FramesWeNeed() const { return Need(side_); }
  float ActionTurn() {
    const uint32_t turning = At<uint16_t>(action_ + kActionTurning);
    const uint64_t table = CallFromPesFrame<uint64_t>(s_, pes_fn_1406B0ED0);
    return CallFromPesFrame<float>(s_, pes_fn_1406B1C70, table, turning, 0, 0);
  }
  float HisReading() { return CallFromPesFrame<float>(s_, pes_fn_140477130, motion_); }
  float FramesAMetre() {
    const float value = CallFromPesFrame<float>(s_, pes_fn_140A756F0, 2, 2);
    return CallFromPesFrame<float>(s_, pes_fn_14043C430, value);
  }

 private:
  uint64_t Ball() const { return At<uint64_t>(Main() + kMainBall); }
  float Fps() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  uint64_t Scene() {
    return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(turn_ + kTurnMatch) + kMatchScene), 0);
  }
  uint32_t Need(uint32_t side) const { return uint32_t(int64_t(At<float>(analysis_ + kAnalysisReach + side * kReachBytes + 4))); }

  PesState& s_;
  const uint64_t turn_;
  const uint32_t me_, side_, other_;
  const uint64_t match_, analysis_;
  uint64_t motion_ = 0, action_ = 0;
  uint8_t end_ = 0;
  float way_out_ = 0;
  Vec3 ball_{};
};

// (whose turn, is it late, in how many frames) -> does he let it go
void DoesHeLetItGo(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const bool late = uint8_t(s.gpr[RDX]) != 0;
  const uint8_t frames = uint8_t(s.gpr[R8]);
  Keeper he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::keeper_penalty::LetsItGo(he, {}, late, frames);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140506BA0, DoesHeLetItGo, 1)
