// Between PES's match and kick.hpp: the man in the middle of a kick (0x14210DD60).
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "kick.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A489F0) X(140A48910) X(14063C980) X(140A85E80) X(1405CE4E0) X(142110840) X(1421105B0) X(14211F010) X(140A73E90) X(14211F050)       \
  X(142119D00) X(142119D20) X(14211EEC0) X(142110AC0) X(142119DF0) X(14210E790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x78;   // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kAnswerAt = 0x20;  // where on it PES keeps the answer it looks at

// PES's brain for the man at the ball.
constexpr uint64_t kPlayer = 0x1C, kMovingTo = 0xB8, kThoughts = 0x3E20, kThroughPassThought = 0x3740;
constexpr uint64_t kMayBreakOff = 0x4179, kCommand = 0x417C, kDoing = 0x41E0, kAnswer = 0x41E8;
constexpr uint64_t kClipMotion = 0x01, kInfoMotion = 0x14;
constexpr int kThroughPass = 3, kCrossKind = 7, kLongBallKind = 9, kKinds = 25, kPass = 2, kCarrying = 3;
constexpr int8_t kLongPassMotion = 8;

class Man {
 public:
  Man(PesState& s, uint64_t brain, uint64_t thought, uint64_t stack)
      : s_(s), brain_(brain), thought_(thought), stack_(stack), me_(At<uint32_t>(brain + kPlayer)) {}

  void NoteTheKick() {
    info_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), me_);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), me_);
    const uint64_t kind = Ask<uint64_t>(pes_fn_14063C980, At<uint32_t>(brain_ + kDoing));
    const uint64_t act = Ask<uint64_t>(pes_fn_140A85E80, At<uint32_t>(brain_ + kCommand + 4));
    constexpr uint64_t kSays = 0x142BEE870;
    Do(pes_fn_1405CE4E0, me_, kSays, act, kind);
  }

  bool MayBreakOffNow() const { return At<uint8_t>(brain_ + kMayBreakOff) != 0; }
  bool FindsReasonToBreakOff() { return Ask<bool>(pes_fn_142110840, brain_, thought_); }
  void CarryTheBallInstead() {
    At<uint8_t>(brain_ + kMayBreakOff) = 0;
    ClearTheCommand();
    At<uint8_t>(brain_ + kBrokenOff) = 1;
    At<int32_t>(brain_ + kCommand + 4) = kCarrying;
    ClearTheAim();
    std::memcpy(reinterpret_cast<void*>(brain_ + kAim), reinterpret_cast<const void*>(brain_ + kMovingTo), 12);  // the way he moves
    const int doing = At<int32_t>(brain_ + kDoing);
    At<int32_t>(brain_ + kAim + 0x0C) = 0;
    ForgetWhatHeDid(doing);
    Do(pes_fn_142119D20, brain_ + kAnswer);
  }
  void KeepKicking() { At<uint8_t>(brain_ + kBrokenOff) = 0; }

  bool IsUpThePitch() const { return At<Himself>(At<uint64_t>(thought_)).up_the_pitch > 0; }
  bool IsInALongKick() const { return At<int8_t>(clip_ + kClipMotion) == kLongPassMotion || At<int32_t>(info_ + kInfoMotion) == kLongPassMotion; }
  bool ChoseACrossOrALongBall() const {
    const int doing = At<int32_t>(brain_ + kDoing);
    return doing == kCrossKind || doing == kLongBallKind;
  }
  // The thought of a ball into space, made anew; it counts when it is old enough to act on.
  bool SeesAThroughPassNow() {
    Do(pes_fn_142119D00, stack_ + kAnswerAt);
    const uint64_t thought = brain_ + kThroughPassThought;
    Do(pes_fn_14211EEC0, thought, thought_);
    if (At<int32_t>(Ask<uint64_t>(pes_fn_140A73E90, thought) + 0x1C) != -1 && Ask<bool>(pes_fn_142110AC0, brain_, kThroughPass, thought)) {
      const uint64_t answer = Ask<uint64_t>(pes_fn_140A73E90, thought);
      std::memcpy(reinterpret_cast<void*>(stack_ + kAnswerAt), reinterpret_cast<const void*>(answer), kAnswerBytes);
      Do(pes_fn_14211F010, thought);
    }
    constexpr int kThroughTheLine = 3;
    return Ask<bool>(pes_fn_142119DF0, stack_ + kAnswerAt) && At<int32_t>(stack_ + kAnswerAt) == kPass &&
           At<int32_t>(stack_ + kAnswerAt + 0x0C) == kThroughTheLine;
  }
  void PlayItInstead() {
    ForgetWhatHeDid(At<int32_t>(brain_ + kDoing));
    std::memcpy(reinterpret_cast<void*>(brain_ + kAnswer), reinterpret_cast<const void*>(stack_ + kAnswerAt), kAnswerBytes);
    At<int32_t>(brain_ + kDoing) = kThroughPass;
    ClearTheCommand();
    Do(pes_fn_14210E790, brain_ + kCommand, stack_ + kAnswerAt, thought_);
  }

  bool HasBrokenOff() const { return At<uint8_t>(brain_ + kBrokenOff) != 0; }
  void LeaveNoCommand() { ClearTheCommand(); }
  void NoteHowItEnded() {
    constexpr uint64_t kBroken = 0x142BEE898, kKept = 0x142BEE8A0, kSays = 0x142BEE8A8;
    Do(pes_fn_1405CE4E0, me_, kSays, HasBrokenOff() ? kBroken : kKept);
  }

 private:
  static constexpr uint64_t kBrokenOff = 0x41D0, kAim = 0x41A0, kAnswerBytes = 28;

  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  void Do(void (*function)(PesState&), Arguments... arguments) {
    CallFromPesFrame(s_, function, arguments...);
  }
  // The part of the command that says where to and how.
  void ClearTheAim() {
    At<uint64_t>(brain_ + kAim) = 0;
    At<uint32_t>(brain_ + kAim + 0x08) = 0;
    At<uint64_t>(brain_ + kAim + 0x0C) = 2;
    At<uint32_t>(brain_ + kAim + 0x14) = 0;
    At<uint8_t>(brain_ + kAim + 0x18) = 0;
    At<uint64_t>(brain_ + kAim + 0x1C) = 0x97;
    At<uint16_t>(brain_ + kAim + 0x24) = 0;
  }
  void ClearTheCommand() {
    const uint64_t at = brain_ + kCommand;
    At<uint64_t>(at + 0x04) = 0;
    At<uint64_t>(at + 0x0C) = 0;
    At<uint32_t>(at + 0x14) = 0;
    At<float>(at + 0x18) = -1;
    At<uint32_t>(at + 0x1C) = 0xFF;
    At<uint16_t>(at + 0x20) = 0;
    ClearTheAim();
    At<uint32_t>(at + 0x4C) = 0xFF;
    At<float>(at + 0x50) = -1;
    At<uint16_t>(at + 0x54) = 0;
    At<uint8_t>(at + 0x56) = 0;
    At<uint8_t>(at) = 1;
  }
  // The thought he was acting on starts again.
  void ForgetWhatHeDid(int doing) {
    if (doing >= kKinds) return;
    const uint64_t thought = Ask<uint64_t>(pes_fn_1421105B0, brain_, doing);
    if (!thought) return;
    Do(pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(thought) + 8)).fn, thought);
    Do(pes_fn_14211F010, thought);
    const uint64_t answer = Ask<uint64_t>(pes_fn_140A73E90, thought);
    Do(pes_fn_14211F050, brain_ + kThoughts, At<uint32_t>(brain_ + kDoing), answer);
  }

  PesState& s_;
  const uint64_t brain_, thought_, stack_;
  const uint32_t me_;
  uint64_t info_ = 0, clip_ = 0;
};

// (the brain, what he knows)
void Kick(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], s.gpr[RDX], entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_kick::GoThroughWithTheKick(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14210DD60, Kick, {s.gpr[RCX] + kMayBreakOff, 0x4204 - kMayBreakOff})
