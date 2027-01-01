// Between PES's match and pace.hpp (0x140676F40).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "pace.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48910) X(140A48A10) X(140A75BE0) X(140A6E150) X(140A6E5E0) X(140A6E6B0) X(140A71540) X(140481B00) X(140A3E7D0) X(140A60530)          \
  X(140A62E40) X(140A6E0D0) X(140A3E190) X(140A6CE10) X(140679470) X(140A6E1C0) X(14044E0D0) X(140679D00) X(141E532D0) X(140A6C6D0)          \
  X(140A6CF70) X(140A6E340)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xE8;  // PES's stack below its caller's
constexpr uint64_t kEvent = 0x40;  // lent to 0x140A3E7D0 and 0x140A6C6D0
constexpr uint64_t kFlagAbove = 0x10;  // the answer byte, in the caller's room
constexpr uint64_t kArgBall = 0x28, kArgPace = 0x30, kArgWaited = 0x38, kArgNoted = 0x40, kArgCase = 0x48;
constexpr uint64_t kPlayers = 0x1436F3DC8;
// The asker.
constexpr uint64_t kAskUnknown08 = 0x08, kAskTeamFirst = 0x18, kAskTeamSecond = 0x20, kAskSides = 0x28, kAskAnalysis = 0x40,
                   kAskMatch = 0x48, kAskBall = 0x58, kAskMe = 0x60;
constexpr uint64_t kUnknown1448 = 0x1448, kAnalysisExpected = 0x24838, kTeamDirection = 0x254, kMotionFacing = 0x554;
constexpr uint64_t kClipMotion = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C, kClipPhase = 0x40, kClipPlace = 0x11C;

struct Vec {
  float x, y, z;
};

class Opponent {
 public:
  Opponent(PesState& s, uint64_t entry)
      : s_(s), first_(s.gpr[RCX]), ask_(s.gpr[RDX]), who_(s.gpr[R8]), place_(s.gpr[R9]), entry_(entry), stack_(entry - kFrame),
        analysis_(At<uint64_t>(ask_ + kAskAnalysis)), match_(At<uint64_t>(ask_ + kAskMatch)) {}

  int Me() const { return At<int32_t>(ask_ + kAskMe); }
  int Him() const { return At<int32_t>(who_); }
  bool IsAnOpponent() {
    At<uint8_t>(entry_ + kFlagAbove) = 0;
    const int me = Me();
    const uint64_t team = At<uint64_t>(ask_ + (me >= 11 && me < 22 ? kAskTeamSecond : kAskTeamFirst));
    team_ = team;
    const int him = Him();
    if (uint32_t(him) > 21) return false;
    return (me >= 11 && me < 22) != (him >= 11);
  }
  void LooksAtHim() {
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Players(), uint32_t(Him()));
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(Him()));
    gait_ = Ask<int32_t>(pes_fn_140A75BE0, motion_);
    At<uint8_t>(Arg(kArgWaited)) = 0;
  }
  uint8_t ClipPhase() const { return At<uint8_t>(clip_ + kClipPhase); }
  uint16_t ClipContact() const { return At<uint16_t>(clip_ + kClipContact); }
  uint16_t ClipFrame() const { return At<uint16_t>(clip_ + kClipFrame); }
  bool Is6E150() { return Ask<bool>(pes_fn_140A6E150, Kind()); }
  bool IsTouch() { return Ask<bool>(pes_fn_140A6E5E0, Kind()); }
  bool IsMovedStepByStep() { return Ask<bool>(pes_fn_140A6E6B0, motion_); }
  bool IsExpected() const { return At<uint32_t>(analysis_ + kAnalysisExpected) == uint32_t(Him()); }
  float OffHisForward() {
    const float forward = Ask<float>(pes_fn_140A71540, analysis_, uint32_t(At<uint8_t>(team_ + kTeamDirection)));
    return Ask<float>(pes_fn_140481B00, motion_ + kMotionFacing, forward);
  }
  uint32_t HolderOfTheMoment() { return HolderBy(stack_ + kEvent); }
  uint32_t HolderAgain() { return HolderBy(entry_ + kFlagAbove); }  // PES lends the answer byte's room
  bool Is6E0D0() { return Ask<bool>(pes_fn_140A6E0D0, Kind()); }
  bool Refuses(bool held) {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, match_, 0u);
    return Ask<bool>(pes_fn_140A6CE10, event, uint32_t(held), 0u);
  }
  void JudgesTheTouch() {
    Ask<void>(pes_fn_140679470, first_, ask_, who_, entry_ + kFlagAbove, place_, Arg(kArgCase));
    found_ = At<uint8_t>(entry_ + kFlagAbove);
  }
  bool Is6E1C0() { return Ask<bool>(pes_fn_140A6E1C0, Kind()); }
  float FigureOf(int man) { return Ask<float>(pes_fn_14044E0D0, analysis_, uint32_t(man)); }
  void JudgesTheReadyOne() {
    Ask<void>(pes_fn_140679D00, first_, ask_, who_, entry_ + kFlagAbove, Arg(kArgNoted), place_, Arg(kArgCase));
    found_ = At<uint8_t>(entry_ + kFlagAbove);
  }
  bool Flag() const { return found_ != 0; }
  bool Is6E340() { return Ask<bool>(pes_fn_140A6E340, Kind()); }
  bool MayWaitForHim() {
    const uint64_t noted = At<uint64_t>(ask_ + kAskUnknown08);
    his_clip_ = Ask<uint64_t>(pes_fn_140A48910, Players(), uint32_t(Him()));
    return At<uint32_t>(noted + kUnknown1448) != 0;
  }
  void TakesHisClipPlace() {
    found_ = 1;
    At<uint8_t>(Arg(kArgWaited)) = 1;
    const uint64_t from = his_clip_ + kClipPlace;
    if (place_ != from) At<uint32_t>(place_) = At<uint32_t>(from);
    At<uint32_t>(Arg(kArgCase)) = 3;
  }
  float SpeedKmh(float share) {
    const float per_tick = share / Ask<float>(pes_fn_141E532D0);
    const Vec& v = At<Vec>(Ask<uint64_t>(pes_fn_140A6C6D0, motion_, stack_ + kEvent, per_tick));
    const float x = v.x, y = v.y, z = v.z;
    const float hour = Ask<float>(pes_fn_141E532D0) * 60.0f * 60.0f / 1000.0f;
    return hour * std::sqrt(y * y + x * x + z * z);
  }
  void TakesTheBallAt(uint32_t ticks) {
    const uint64_t at = Ask<uint64_t>(pes_fn_140A6CF70, At<uint64_t>(ask_ + kAskBall), ticks);
    if (Arg(kArgBall) != at) At<Vec>(Arg(kArgBall)) = At<Vec>(at);
  }
  uint32_t Case() const { return At<uint32_t>(Arg(kArgCase)); }
  int Gait() const { return gait_; }
  bool IsNoted() const { return At<uint8_t>(Arg(kArgNoted)) != 0; }
  bool IsWaitedFor() const { return At<uint8_t>(Arg(kArgWaited)) != 0; }
  float PerTick(float kmh) { return kmh * 1000.0f / (Ask<float>(pes_fn_141E532D0) * 3600.0f); }
  void WritesThePace(float pace) { At<float>(Arg(kArgPace)) = pace; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint64_t Arg(uint64_t offset) const { return At<uint64_t>(entry_ + offset); }
  int Kind() const { return At<int8_t>(clip_ + kClipMotion); }
  uint32_t HolderBy(uint64_t room) {
    Ask<void>(pes_fn_140A3E7D0, match_, room, 0u);
    if (!Ask<bool>(pes_fn_140A60530, room)) return 255;
    const uint64_t what = At<uint64_t>(room);
    const uint64_t side = At<uint64_t>(ask_ + kAskSides + int64_t(int32_t(what)) * 8);
    return Ask<uint32_t>(pes_fn_140A62E40, side, what);
  }

  PesState& s_;
  const uint64_t first_, ask_, who_, place_, entry_, stack_, analysis_, match_;
  uint64_t team_ = 0, clip_ = 0, motion_ = 0, his_clip_ = 0;
  int gait_ = 0;
  uint8_t found_ = 0;
};

// (?, the asker, whose number, a place, the ball's place, the pace, waited for, noted, the case) -> whether he comes
void DoesTheOpponentCome(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Opponent he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool comes = pes::opponent_pace::Comes(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = comes;
}

}  // namespace

PES_REPLACE_ANSWERS(140676F40, DoesTheOpponentCome, 1, {At<uint64_t>(s.gpr[RSP] + kArgBall), 12}, {At<uint64_t>(s.gpr[RSP] + kArgPace), 4},
                    {At<uint64_t>(s.gpr[RSP] + kArgWaited), 1}, {At<uint64_t>(s.gpr[RSP] + kArgCase), 4}, {s.gpr[R9], 4})
