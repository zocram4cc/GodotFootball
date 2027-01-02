// 0x14092BBB0 as PES calls it: (the man's state, context). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "wish.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A638C0) X(1406EBF80) X(140928440) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::Main;
namespace wish = pes::team_wish;
enum { RCX = 1, RDX = 2 };

constexpr uint64_t kManNumber = 0x18, kObject7D8 = 0x7D8, kMatchAi = 0x7E0, kStart = 0xAD38, kState = 0xB5AC, kHisWord = 0xB60C,
                   kStartedAt = 0xC778, kTeamWords = 0xB7F8, kMainSlots = 0x180, kMainMatch = 0x270, kMatchFrame = 0x1198,
                   kSlotMan = 0x20, kSlotByte = 0x0D, kSlotBytes = 116;
constexpr int kSlots = 24;

class Ask final : public wish::Asks {
 public:
  Ask(PesState& s, uint64_t self, uint64_t ctx) : s_(s), self_(self), ctx_(ctx) {
    const int32_t man = At<int32_t>(self + kManNumber);
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), int(man >= 11 && man < 22));
    word_ = At<int32_t>(team + kTeamWords + 4 * (uint32_t(man) <= 21 ? man % 11 : 0));
    slots_ = At<uint64_t>(Main() + kMainSlots);
    frame_ = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame);
  }
  int TeamsWord() override { return word_; }
  bool IsRuledOut() override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A638C0, At<uint64_t>(self_ + kMatchAi), At<int32_t>(self_ + kManNumber)) &&
           CallFromPesFrame<bool>(s_, pes_fn_1406EBF80, At<uint64_t>(self_ + kObject7D8)) && At<int32_t>(self_ + kState) == 3;
  }
  bool SlotByteIsClear() override {
    const int32_t man = At<int32_t>(self_ + kManNumber);
    if (uint32_t(man) > 21) return false;
    for (int i = 0; i < kSlots; ++i)
      if (At<int32_t>(slots_ + kSlotBytes * i + kSlotMan) == man) return At<uint8_t>(slots_ + kSlotBytes * i + kSlotByte) == 0;
    return false;
  }
  bool MayStart() override { return CallFromPesFrame<bool>(s_, pes_fn_140928440, ctx_, self_ + kStart); }
  int Frame() override { return frame_; }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  int StartedAt() override { return At<int32_t>(self_ + kStartedAt); }
  void SetStartedAt(int frame) override { At<int32_t>(self_ + kStartedAt) = frame; }
  void SetHisWord(int word) override { At<int32_t>(self_ + kHisWord) = word; }

 private:
  PesState& s_;
  const uint64_t self_, ctx_;
  uint64_t slots_ = 0;
  int word_ = 0, frame_ = 0;
};

void TakeTheWord(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  Ask ask(s, s.gpr[RCX], s.gpr[RDX]);
  const wish::Numbers numbers;
  wish::TakeTheTeamsWord(ask, numbers);
}

}  // namespace

PES_REPLACE(14092BBB0, TakeTheWord, {s.gpr[RCX] + kHisWord, 4}, {s.gpr[RCX] + kStartedAt, 4})
