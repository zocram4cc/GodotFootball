// Between PES's match and scripted.hpp: 0x1409246A0 (the man's object) answers a byte.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "scripted.hpp"

#define PES_FUNCTIONS(X) \
  X(14042D470) X(140439E50) X(14044E0D0) X(1404583B0) X(140479470) X(140A48910) X(140A489A0) X(140A489F0) X(140A48A10) X(140A57650) X(140A57710) X(140A57800) X(140A62690) X(140A6C6D0) X(140A6CF30) X(140A6E130) X(140A6E150) X(140A6E1E0) X(140A6E3F0) X(140A6E5E0) X(140A73E40) X(141E532D0) X(141E532E0) X(14234E8E0) X(1423E7FD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::scripted_dead_ball;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's
constexpr uint64_t kSelfNumber = 0x18, kSelfTeams = 0x7E0, kSelfCount = 0xACCC, kSelfLatch = 0xACD0;
constexpr uint64_t kMainPads = 0x180, kMainFlow = 0x3B0;
constexpr uint64_t kMatchState = 0x116C, kMatchRestartKind = 0x1554, kMatchPhase = 0x1574;
constexpr uint64_t kAnalysisSideTime = 0x24844, kAnalysisTakerA = 0x251F8, kAnalysisTakerB = 0x251F9;
constexpr uint64_t kClipMotion = 0x01, kClipKind = 0x40, kClipTarget = 0x11C, kMotionTarget = 0x554, kActionMark = 0x12B0;

class Scripted {
 public:
  explicit Scripted(PesState& s) : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - kFrame), self_(s.gpr[RCX]) { s_.gpr[RSP] = frame_; }
  ~Scripted() { s_.gpr[RSP] = entry_; }

  void LookHimUp() {
    match_ = At<uint64_t>(Main() + kMainMatch);
    ball_ = At<uint64_t>(Main() + kMainBall);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), Number());
    action_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), Number());
    analysis_ = At<uint64_t>(At<uint64_t>(self_ + kSelfTeams) + kTeamsAnalysis);
    field_ = At<uint64_t>(Main() + kMainField);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), Number());
    script_ = Ask<uint64_t>(pes_fn_140A489A0, Main(), Number());
  }
  int ScriptAction() { return Ask<int32_t>(pes_fn_140A73E40, script_, 1); }
  bool HasAClip() const { return clip_ != 0; }
  int Clip() const { return At<uint8_t>(clip_ + kClipMotion); }

  // The questions PES asks of his clip. A walking clip never answers no (what PES asks there changes nothing); one with a target can.
  bool AsksTheClip() {
    if (AskClip(pes_fn_140A6E1E0) || AskClip(pes_fn_140A6E130)) {
      const float walk = kNumbers.walk_per_s / Ask<float>(pes_fn_141E532D0);
      const uint64_t v = Ask<uint64_t>(pes_fn_140A6C6D0, motion_, frame_ + 0x20, walk);
      const float x = At<float>(v), z = At<float>(v + 8);
      Ask<float>(pes_fn_14042D470, std::sqrt(z * z + x * x));  // answer unused
      const int kind = At<int8_t>(clip_ + kClipKind);
      if (kind != 2 && kind != 5 && AskClip(pes_fn_140A6E3F0)) {
        const int first = ScriptAction();
        if (first != 8 && ScriptAction() != 9 && ScriptAction() != 6) ScriptAction();  // PES asks and drops the answers
      }
      return true;
    }
    if (!AskClip(pes_fn_140A6E5E0) && !AskClip(pes_fn_140A6E150)) return true;
    return !(Ask<float>(pes_fn_1404583B0, clip_ + kClipTarget, motion_ + kMotionTarget) > kNumbers.clip_target_within);
  }
  bool HasEverything() const { return match_ && ball_ && motion_ && field_ && analysis_ && clip_; }

  bool IsADeadBallTakersMoment() const { return At<uint8_t>(analysis_ + kAnalysisTakerA) || At<uint8_t>(analysis_ + kAnalysisTakerB); }
  // Anyone but the man 0x140A62690 names stays; that man too, unless he may go.
  bool TakerStaysScripted() {
    if (Ask<uint32_t>(pes_fn_140A62690, At<uint64_t>(self_ + kSelfTeams), Side()) != Number()) return true;
    const uint64_t flow = At<uint64_t>(Main() + kMainFlow);
    if (flow && Ask<bool>(pes_fn_1423E7FD0, flow)) {
      for (const int kind : {8, 17, 15, 14})
        if (Ask<int32_t>(pes_fn_14234E8E0, flow) == kind) return true;
    }
    return !(kNumbers.loose_at_least > Ask<float>(pes_fn_14044E0D0, analysis_, Number()));
  }

  float MeasureApart() {
    const uint64_t ball = Ask<uint64_t>(pes_fn_140A57800, ball_);
    apart_ = Distance(ball);
    return apart_;
  }
  float Apart() const { return apart_; }
  bool IsHisSideSoon(float seconds) {
    const float theirs = At<float>(analysis_ + kAnalysisSideTime + uint64_t(Side()) * 88);
    return Ask<float>(pes_fn_141E532D0) * seconds > theirs;
  }
  bool IsMatchAtOne() const { return At<int32_t>(match_ + kMatchState) == 1; }
  bool IsMatchThreeOrFive() const {
    const int phase = At<int32_t>(match_ + kMatchPhase);
    return phase == 3 || phase == 5;
  }
  float MeasureBallSpeed() {
    const float speed = Ask<float>(pes_fn_140A57650, ball_, 0);
    speed_ = Ask<float>(pes_fn_14042D470, speed);
    return speed_;
  }
  float BallSpeed() const { return speed_; }
  int RestartKind() const { return At<int32_t>(match_ + kMatchRestartKind); }

  bool IsBallWithinLength() { return !(std::fabs(At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_))) > At<float>(field_)); }
  bool IsBallWithinWidth() { return !(std::fabs(At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_) + 8)) > At<float>(field_ + 4)); }
  float BallHeight() { return At<float>(Ask<uint64_t>(pes_fn_140A57800, ball_) + 4); }
  // 0x140A6CF30: a point of the ball's way (INF where it comes down).
  float FlatFromTheLanding() { return Flat(Ask<uint64_t>(pes_fn_140A6CF30, ball_, 0)); }
  float FromTheLanding() { return Distance(Ask<uint64_t>(pes_fn_140A6CF30, ball_, 0)); }
  bool IsTheLandingWithinLength() { return !Beyond(At<float>(field_), 0); }
  bool IsTheLandingWithinWidth() { return !Beyond(At<float>(field_ + 4), 8); }

  uint32_t Count() const { return At<uint32_t>(self_ + kSelfCount); }
  void SetCount(uint32_t v) { At<uint32_t>(self_ + kSelfCount) = v; }
  uint32_t TicksPerSecond() { return Ask<uint32_t>(pes_fn_141E532E0); }

  bool HasPads() {
    pads_ = At<uint64_t>(Main() + kMainPads);
    return pads_ != 0;
  }
  // 0x140479470 (INF: a pad has him). PES asks anew each time.
  bool IsAtAPad() { return Ask<bool>(pes_fn_140479470, pads_, Number()); }
  bool HasAnAction() const { return action_ != 0; }
  float FromHisMark() const {
    const float z = At<float>(motion_ + kMotionPosition + 8) - At<float>(action_ + kActionMark + 8);
    const float x = At<float>(motion_ + kMotionPosition) - At<float>(action_ + kActionMark);
    return std::sqrt(z * z + x * x);
  }
  bool IsPadRestart() const { return uint32_t(At<int32_t>(match_ + kMatchPhase) - 1) <= 1; }
  bool ClipLatches() { return AskClip(pes_fn_140A6E150); }
  float DegreesOffTheBall() {
    const uint64_t ball = Ask<uint64_t>(pes_fn_140A57800, ball_);
    Ask(pes_fn_140439E50, frame_ + 0xE0, ball, motion_ + kMotionPosition);
    const uint64_t his = Ask<uint64_t>(pes_fn_140A57710, ball_);
    float off = At<float>(frame_ + 0xE0) - At<float>(his);
    if (std::fabs(off) > kNumbers.half_turn) off -= (0.f > off ? -1.f : 1.f) * kNumbers.turn;
    return std::fabs(off);
  }
  void Latch() { At<uint8_t>(self_ + kSelfLatch) = 1; }
  bool IsLatched() const { return At<uint8_t>(self_ + kSelfLatch) != 0; }

 private:
  uint32_t Number() const { return At<uint32_t>(self_ + kSelfNumber); }
  uint32_t Side() const { return Number() >= kTeamSize && Number() < kPlayers; }
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  bool AskClip(void (*function)(PesState&)) { return Ask<bool>(function, uint64_t(int64_t(At<int8_t>(clip_ + kClipMotion)))); }
  float Distance(uint64_t to) const {
    const uint64_t at = motion_ + kMotionPosition;
    const float y = At<float>(at + 4) - At<float>(to + 4), x = At<float>(at) - At<float>(to), z = At<float>(at + 8) - At<float>(to + 8);
    return std::sqrt(y * y + x * x + z * z);
  }
  float Flat(uint64_t to) const {
    const uint64_t at = motion_ + kMotionPosition;
    const float z = At<float>(at + 8) - At<float>(to + 8), x = At<float>(at) - At<float>(to);
    return std::sqrt(z * z + x * x);
  }
  // Whether the point's coordinate lies beyond the line (also for no number, as PES compares).
  bool Beyond(float line, uint64_t axis) {
    const float v = std::fabs(At<float>(Ask<uint64_t>(pes_fn_140A6CF30, ball_, 0) + axis));
    return !(line >= v);
  }

  PesState& s_;
  const uint64_t entry_, frame_, self_;
  uint64_t match_ = 0, ball_ = 0, motion_ = 0, action_ = 0, analysis_ = 0, field_ = 0, clip_ = 0, script_ = 0, pads_ = 0;
  float apart_ = 0.f, speed_ = 0.f;
};

void StillScriptedReplaced(PesState& s) {
  bool scripted;
  {
    Scripted he(s);
    scripted = IsStillScripted(he);
  }
  s.gpr[RAX] = scripted;
}

}  // namespace

PES_REPLACE_ANSWERS(1409246A0, StillScriptedReplaced, 1, {s.gpr[RCX] + kSelfCount, 8})
