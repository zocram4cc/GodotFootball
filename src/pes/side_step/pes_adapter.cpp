// Between PES's match and step.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "step.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A5A640) X(1408BFC90) X(140922FF0) X(140A606C0) X(140926B00) X(140929930) X(14058F0F0) X(140928FC0) X(140A60550) \
  X(140926890) X(14092FAD0) X(14092AF10) X(140A59280) X(140A58EF0) X(14092AD40) X(140A59290) X(140921170)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kMan = 0x18, kMainHeld = 0x90, kMainStates = 0x1A8, kMatchFlag = 0x1314;
constexpr uint64_t kOutA = 0x7C8, kMarkMoving = 0x7C9, kMarkIdle = 0x7CA, kByte7CC = 0x7CC, kPointer7D0 = 0x7D0, kPointer7D8 = 0x7D8, kByte86D = 0x86D;
constexpr uint64_t kC76D = 0xC76D, kBegun = 0x19E88, kOwned = 0x1A488, kPlans = 0x1A4D8, kA4F8 = 0x1A4F8;
constexpr uint64_t kSteps = 0x1436F391C;  // PES counts the steps here and lays its stack out by the count
constexpr uint64_t kFrame = 0x58;

class PesMatch final : public pes::side_step::Match {
 public:
  PesMatch(PesState& s, uint64_t self) : s_(s), self_(self), match_(At<uint64_t>(Main() + pes::carrier::kMainMatch)) {
    const uint32_t man = At<uint32_t>(self_ + kMan);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), man >= 11 && man < 22 ? 1 : 0);
    states_ = At<uint64_t>(Main() + kMainStates);
  }

  void Prepare() override {
    const uint64_t held = At<uint64_t>(Main() + kMainHeld);
    if (held != 0) {
      const uint8_t which = Ask<uint8_t>(pes_fn_140A5A640, held, At<uint32_t>(self_ + kMan));
      Ask<void>(pes_fn_1408BFC90, self_, which);
    }
    s_.wr(self_ + kOutA, 1, 1);
    chosen_ = Ask<uint64_t>(pes_fn_140922FF0, self_ + kOwned);
    s_.wr(At<uint64_t>(self_ + kPointer7D8) + 0x3AD8, chosen_, 8);
  }
  bool Held606C0() override { return Ask<bool>(pes_fn_140A606C0, states_); }
  bool Flag1314() override { return At<uint8_t>(match_ + kMatchFlag) != 0; }
  int State60550() override { return Ask<int32_t>(pes_fn_140A60550, states_, At<uint32_t>(self_ + kMan)); }
  void Look26890() override { Ask<void>(pes_fn_140926890, self_, match_, chosen_); }
  bool Think() override {
    const bool chose = Ask<bool>(pes_fn_140926B00, self_, match_, team_, chosen_);
    s_.wr(self_ + kMarkIdle, 1, 1);
    return chose;
  }
  void MarkIdle() override { s_.wr(self_ + kMarkIdle, 256, 2); }
  void MarkMoving() override { s_.wr(self_ + kMarkMoving, 0, 2); }
  bool Begun() override { return At<uint64_t>(self_ + kBegun) != 0; }
  void Restart() override {
    const uint64_t plan = Ask<uint64_t>(pes_fn_140929930, self_ + kPlans);
    s_.wr(self_ + kBegun, plan, 8);
    Ask<void>(pes_fn_14058F0F0, plan);
  }
  void Take28FC0() override { Ask<void>(pes_fn_140928FC0, self_, chosen_); }
  void ForgetA4F8() override {
    if (At<uint64_t>(self_ + kA4F8) != 0) s_.wr(self_ + kA4F8, 0, 8);
  }
  void ForgetC76D() override { s_.wr(self_ + kC76D, 0, 1); }
  void Finish(bool chose) override {
    s_.wr(At<uint64_t>(self_ + kPointer7D8) + 0xA06, chose, 1);
    // PES takes 16, 16, 32 or 48 bytes more of the stack by the count, and its last calls run below them.
    const uint64_t taken = (4 * (3 * uint64_t(At<uint32_t>(kSteps) & 3) + 1) + 15) & ~uint64_t{15};
    s_.gpr[RSP] -= taken;
    Ask<void>(pes_fn_14092FAD0, self_, chosen_);
    s_.wr(kSteps, At<uint32_t>(kSteps) + 1, 4);
    Ask<void>(pes_fn_14092AF10, self_, chosen_);
    s_.wr(chosen_ + 0x1468, At<uint8_t>(At<uint64_t>(self_ + kPointer7D0) + 0x5B), 1);
    s_.wr(chosen_ + 0x1469, At<uint8_t>(self_ + kByte7CC), 1);
    Ask<void>(pes_fn_140A59280, chosen_, At<uint8_t>(self_ + kByte86D));
    if (Ask<bool>(pes_fn_140A58EF0, chosen_)) {
      Ask<void>(pes_fn_14092AD40, self_, 6);
      Ask<void>(pes_fn_140A59290, chosen_, 0);
    }
    Ask<void>(pes_fn_140921170, self_ + kOwned);
    s_.gpr[RSP] += taken;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }

  PesState& s_;
  uint64_t self_, match_, team_ = 0, states_ = 0, chosen_ = 0;
};

// (the man's thinking)
void Step(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, self);
  pes::side_step::Step(match);
  s.gpr[RSP] += kFrame;
}

}  // namespace

PES_REPLACE_ORDERS(140925470, Step)
