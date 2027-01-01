// Between PES's match and command.hpp: the command of an action (0x1405140E0, which 0x1409F5240 calls with the match's table of makers).
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"
#include "command.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48910)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there
// The man's motion: the action his body is in, and the one behind a paused one.
constexpr uint64_t kMotionAction = 0x5D0, kMotionActionBehind = 0x5D4;
constexpr int kPausedAction = 0x0E;
// What he is told (the command), and a maker.
constexpr uint64_t kToldKind = 0x1978, kToldUnknown19AD = 0x19AD, kToldMadeAt = 0x10E4, kToldPlace = 0x8B0, kToldCatchPlace = 0x1988;
constexpr uint64_t kMakerKind = 0x08, kMakerUnknownC = 0x0C, kPrepare = 0x08, kMake = 0x10;
constexpr uint64_t kMatchFrame = 0x1198;

class Man {
 public:
  Man(PesState& s, uint64_t makers, uint64_t turn, uint64_t told, uint64_t action)
      : s_(s), makers_(makers), turn_(turn), told_(told), action_(action), match_(At<uint64_t>(Main() + kMainMatch)) {}

  int Action() const { return chosen_; }  // as it was when the command was begun: a maker may change the one it is given

  bool IsNewAction() {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), At<uint32_t>(turn_ + 4));
    CallFromPesFrame(s_, pes_fn_140A48910, Main(), At<uint32_t>(turn_ + 4));  // PES asks and does not use it
    chosen_ = At<int32_t>(action_);
    const int now = At<int32_t>(motion + kMotionAction);
    return !(Action() == now || (now == kPausedAction && Action() == At<int32_t>(motion + kMotionActionBehind)));
  }
  bool HasAMaker() const { return At<uint64_t>(makers_ + 8 * uint64_t(uint8_t(Action()))) != 0; }  // PES looks by the low byte here
  void PrepareTheMaker() { CallFromPesFrame(s_, Method(kPrepare), Maker(), told_); }
  void AskTheMaker() { CallFromPesFrame(s_, Method(kMake), Maker(), turn_, told_, action_); }
  void NoteWhenAndHow() {
    At<int32_t>(told_ + kToldKind) = At<int32_t>(Maker() + kMakerKind);
    At<uint8_t>(told_ + kToldUnknown19AD) = At<uint8_t>(Maker() + kMakerUnknownC);
    At<int32_t>(told_ + kToldMadeAt) = At<int32_t>(match_ + kMatchFrame);
  }
  void KeepTheCatchPlace() { std::memcpy(reinterpret_cast<void*>(told_ + kToldCatchPlace), reinterpret_cast<const void*>(told_ + kToldPlace), 12); }

 private:
  uint64_t Maker() const { return At<uint64_t>(makers_ + 8 * int64_t(Action())); }
  void (*Method(uint64_t slot) const)(PesState&) { return pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(Maker()) + slot)).fn; }

  PesState& s_;
  const uint64_t makers_, turn_, told_, action_, match_;
  int chosen_ = 0;
};

// (the makers by action, his turn, what he is told, the action)
void Command(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  pes::command::MakeTheCommand(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1405140E0, Command, {s.gpr[R8], 0x1A00})
