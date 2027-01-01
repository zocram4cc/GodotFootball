// 0x1409F4DB0 as PES calls it: (source, context, order buffer). The buffer holds the order before at +0 and the one being built at +0x874.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "turnover.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(1409323D0) X(140A48A10) X(140470EB0) X(140A8F7C0) X(140A6E320) X(140A76240) X(140923690) X(1409307C0) X(1406E1D60)        \
  X(140A06DD0) X(140A6E090) X(140A6E340) X(140A6E1C0) X(140A6E5E0) X(1409322D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace turn = pes::order_turnover;
enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr int kBlock = turn::Numbers::kBlockBytes;
// The order buffer.
constexpr uint64_t kCurrent = 0x874, kKind = 0x878, kAim = 0x894, kAngle = 0xE48, kAngle2 = 0x10C0, kCarried = 0xE60, kByte19B9 = 0x19B9;
// The source.
constexpr uint64_t kNew = 0x10, kAction = 0x14, kRecord5FC = 0x5FC, kMark = 0x890, kSourceAim = 0x894, kFloat898 = 0x898, kByte8A1 = 0x8A1,
                   kChoice = 0x8AC, kRecord8B0 = 0x8B0, kRecord2290 = 0x2290, kCheck2B08 = 0x2B08, kRecord3C70 = 0x3C70, kCheck44E8 = 0x44E8;
constexpr uint64_t kCtxMan = 0x04, kMainSlots = 0x180, kSlotMan = 0x20, kSlotByte = 0x0D, kBodyPlace = 0x55C, kBodyAction = 0x5D0;

class Ask final : public turn::Asks {
 public:
  Ask(PesState& s, uint64_t source, uint64_t ctx, uint64_t buffer) : s_(s), source_(source), ctx_(ctx), buffer_(buffer) {}

  void KeepTheOldOne() override {
    std::memcpy(&At<uint8_t>(buffer_), &At<uint8_t>(buffer_ + kCurrent), kBlock);
    CallFromPesFrame(s_, pes_fn_1409323D0, source_, ctx_, buffer_);
  }
  bool SourceHasAnAction() override { return At<int32_t>(source_ + kAction) != 0; }
  void TakeTheNewOne() override {
    std::memcpy(&At<uint8_t>(buffer_ + kCurrent), &At<uint8_t>(source_ + kNew), kBlock);
    slots_ = At<uint64_t>(Main() + kMainSlots);
    body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), At<int32_t>(ctx_ + kCtxMan));
  }
  int Kind() override { return At<int32_t>(buffer_ + kKind); }
  float AngleOfKind(bool second) override { return At<float>(buffer_ + (second ? kAngle2 : kAngle)); }
  void AimFromTheMan(float angle, float metres, bool second) override {
    At<pes::Vec3>(buffer_ + kAim) = At<pes::Vec3>(body_ + kBodyPlace);
    if (second) CallFromPesFrame(s_, pes_fn_140470EB0, buffer_ + kAim, angle, metres);
    else CallFromPesFrame(s_, pes_fn_140A8F7C0, buffer_ + kAim, AddressOf(angle), metres);
  }
  bool HasASlot() override {
    const int32_t man = At<int32_t>(ctx_ + kCtxMan);
    if (uint32_t(man) > 21) return false;
    for (int i = 0; i < turn::Numbers::kSlots; ++i) {
      const uint64_t slot = slots_ + turn::Numbers::kSlotBytes * i;
      if (At<int32_t>(slot + kSlotMan) == man) {
        slot_ = slot;
        return true;
      }
    }
    return false;
  }
  bool SlotByteSet() override { return At<uint8_t>(slot_ + kSlotByte) != 0; }
  void MarkTheSlot(bool clear) override { At<uint8_t>(source_ + kMark) = clear; }
  float SourceFloat898() override { return At<float>(source_ + kFloat898); }
  int BodyAction() override { return At<int32_t>(body_ + kBodyAction); }
  bool ActionAnswers320() override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E320, At<int32_t>(source_ + kAction)); }
  void AimAtHisTarget() override {
    const uint64_t target = CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, body_);
    At<pes::Vec3>(source_ + kSourceAim) = At<pes::Vec3>(target);
  }
  void CarryTheRecords() override {
    Copy(source_ + kRecord8B0, buffer_);
    CallFromPesFrame(s_, pes_fn_1409307C0, source_, ctx_, buffer_);
    Copy(source_ + kRecord2290, buffer_);
    Copy(buffer_, source_ + kRecord8B0);
    CallFromPesFrame(s_, pes_fn_1406E1D60, buffer_ + kCarried, source_ + kRecord5FC);
    At<uint8_t>(buffer_ + kByte19B9) = At<uint8_t>(source_ + kByte8A1);
  }
  bool ChooseTheLast() override {
    const bool choose = CallFromPesFrame<bool>(s_, pes_fn_140A06DD0, source_ + kChoice, ctx_, buffer_);
    Copy(source_ + kRecord3C70, buffer_);
    return choose;
  }
  void CarryTheLast(bool choose) override {
    if (!choose) return Copy(buffer_, source_ + kRecord2290);
    if (CallFromPesFrame<bool>(s_, pes_fn_140A6E090, At<int32_t>(source_ + kCheck44E8))) return Copy(buffer_, source_ + kRecord3C70);
    if (CallFromPesFrame<bool>(s_, pes_fn_140A6E340, At<int32_t>(source_ + kCheck2B08)) ||
        CallFromPesFrame<bool>(s_, pes_fn_140A6E1C0, At<int32_t>(source_ + kCheck2B08)))
      return Copy(buffer_, source_ + kRecord2290);
    Copy(buffer_, source_ + kRecord3C70);
    if (CallFromPesFrame<bool>(s_, pes_fn_140A6E5E0, At<int32_t>(source_ + kCheck44E8)) &&
        CallFromPesFrame<bool>(s_, pes_fn_140A6E340, At<int32_t>(source_ + kAction)))
      CallFromPesFrame(s_, pes_fn_1406E1D60, buffer_ + kCarried, source_ + kRecord5FC);
  }
  void Finish() override { CallFromPesFrame(s_, pes_fn_1409322D0, source_, ctx_, buffer_); }

 private:
  void Copy(uint64_t to, uint64_t from) { CallFromPesFrame(s_, pes_fn_140923690, to, from); }

  PesState& s_;
  const uint64_t source_, ctx_, buffer_;
  uint64_t slots_ = 0, body_ = 0, slot_ = 0;
};

void TurnTheOrder(PesState& s) {
  Ask ask(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8]);
  const turn::Numbers numbers;
  constexpr uint64_t kFrame = 0x58;  // PES's stack below its caller's: what it calls runs there
  const uint64_t entry = s.gpr[4];
  s.gpr[4] = entry - kFrame;
  turn::Turn(ask, numbers);
  s.gpr[4] = entry;
}

}  // namespace

PES_REPLACE(1409F4DB0, TurnTheOrder, {s.gpr[R8], 0x19BA}, {s.gpr[RCX] + kMark, 0x18})
