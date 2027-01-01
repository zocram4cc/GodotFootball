// 0x1405B6D40 as PES calls it: (context, man, other man). Only this file reads PES.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "mark.hpp"

#define PES_FUNCTIONS(X)                                                                                                          \
  X(140A48910) X(140A48A30) X(140A489F0) X(1405B6870) X(140A72E70) X(140A58830) X(1405B7390) X(140A3E190) X(140A60530)           \
  X(140A62EE0) X(140A48A10) X(140A57710) X(1404583B0) X(140A57800)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace clash = pes::clash_mark;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kCtxOwner = 0x3B8, kEventsOfMatchAi = 0xE0, kTeamForward = 0x254, kMainBall = 0x40, kMainPitch = 0x2AA8,
                   kRecordAction = 0x01, kRecordBits = 0x08, kRecord3C = 0x3C, kRecord44 = 0x44, kRecordPlace = 0x64, kRecordTurn = 0x124,
                   kBodyTurn = 0x554, kEventWho = 0x04;

class Ask final : public clash::Asks {
 public:
  Ask(PesState& s, uint64_t ctx, int man, int other) : s_(s), ctx_(ctx), man_(man), other_(other) {
    mine_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man);
    his_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), other);
  }
  int HisAction() override { return At<int8_t>(his_ + kRecordAction); }
  int MyAction() override { return At<int8_t>(mine_ + kRecordAction); }
  uint32_t HisBits() override { return At<uint32_t>(his_ + kRecordBits); }
  uint32_t MyBits() override { return At<uint32_t>(mine_ + kRecordBits); }
  int His3C() override { return At<uint8_t>(his_ + kRecord3C); }
  int His44() override { return At<int8_t>(his_ + kRecord44); }
  void AskBeforeTheHold() override {
    const int side = man_ >= 11 && man_ < 22;
    forward_ = At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamForward);
    const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
    pad_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), other_);
    float out[4] = {};
    CallFromPesFrame(s_, pes_fn_1405B6870, AddressOf(out), MatchAi(), man_, other_);
    CallFromPesFrame(s_, pes_fn_140A72E70, pitch, out[0], out[2], AddressOf(forward_));
  }
  bool PadAnswers() override { return CallFromPesFrame<bool>(s_, pes_fn_140A58830, pad_); }
  bool IsHeld() override { return CallFromPesFrame<bool>(s_, pes_fn_1405B7390, MatchAi(), man_, other_); }
  bool IsMyEvent6Or7() override {
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(MatchAi() + kEventsOfMatchAi), 0);
    uint64_t who = At<uint64_t>(event + kEventWho);
    int man = 255;
    if (CallFromPesFrame<bool>(s_, pes_fn_140A60530, AddressOf(who)))
      man = CallFromPesFrame<int>(s_, pes_fn_140A62EE0, MatchAi(), uint32_t(who), uint32_t(who >> 32));
    return uint32_t(At<int32_t>(event) - 6) <= 1 && man == man_;
  }
  float HisTurnFromBall_deg() override {
    body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    CallFromPesFrame(s_, pes_fn_140A48A10, Main(), other_);  // PES asks for his body here and uses nothing of it
    const uint64_t ball = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57710, At<uint64_t>(Main() + kMainBall));
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, his_ + kRecordTurn, ball);
  }
  float HisTurnFromMe_deg() override { return CallFromPesFrame<float>(s_, pes_fn_1404583B0, his_ + kRecordTurn, body_ + kBodyTurn); }
  float HisPlaceToBall_m() override {
    const float x = At<float>(his_ + kRecordPlace), z = At<float>(his_ + kRecordPlace + 8);
    const uint64_t ball = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    const float dz = z - At<float>(ball + 8), dx = x - At<float>(ball);
    return std::sqrt(dz * dz + dx * dx);
  }

 private:
  uint64_t MatchAi() const { return At<uint64_t>(At<uint64_t>(ctx_ + kCtxOwner)); }

  PesState& s_;
  const uint64_t ctx_;
  const int man_, other_;
  uint64_t mine_ = 0, his_ = 0, pad_ = 0, body_ = 0;
  uint8_t forward_ = 0;
};

void ClashMark(PesState& s) {
  const pes::StackRoom room(s, 0x88);
  Ask ask(s, s.gpr[RCX], int(uint32_t(s.gpr[RDX])), int(uint32_t(s.gpr[R8])));
  const clash::Numbers numbers;
  s.gpr[RAX] = clash::Mark(ask, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6D40, ClashMark, 1)
