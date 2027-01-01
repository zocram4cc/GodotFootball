// Between PES's match and answer_command.hpp (0x14210E790). Four kinds of answer have functions of their own, which stay translated.
#include <bit>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "answer_command.hpp"
#include "pass.hpp"

#define PES_FUNCTIONS(X) X(14210F090) X(14210EE00) X(14210E880) X(14210ECA0) X(140A48A10) X(140A48910) X(140A6E320) X(140A3C8F0) X(1415A1780)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;

enum { RCX = 1, RDX = 2, R8 = 8 };
constexpr uint64_t kCommandBytes = 0x58, kAnswerValue = 8;

constexpr uint64_t kPassFrame = 0x38, kState = 0x116C, kRestartKind = 0x1554, kMoveByte = 1;
constexpr int kBeingTaken = 3;

class Taker {  // the man on the ball, and what came with his answer
 public:
  Taker(PesState& s, uint64_t thought, uint64_t with)
      : s_(s), with_(with), me_(At<uint32_t>(At<uint64_t>(thought))), match_(At<uint64_t>(pes::carrier::Main() + pes::carrier::kMainMatch)),
        motion_(Motion(me_)),
        record_(pes::Call<uint64_t>(s, pes_fn_140A48910, pes::carrier::Main(), At<uint32_t>(At<uint64_t>(thought)))) {}

  uint8_t Byte(int at) const { return At<uint8_t>(with_ + at); }
  bool Flag(int at) const { return Byte(at) != 0; }
  uint32_t Receiver() const { return At<uint32_t>(with_); }
  int32_t Kind() const { return At<int32_t>(with_ + 4); }
  bool AsksForTheRestartsKick() const { return At<uint8_t>(with_ + 0xB) != 0; }
  bool IsTheBallBeingTaken() const { return At<int32_t>(match_ + kState) == kBeingTaken; }
  bool IsInAMoveThatTakesNoOrder() {  // moves 27 and 28 take one
    if (!pes::Call<bool>(s_, pes_fn_140A6E320, int32_t(At<int8_t>(record_ + kMoveByte)))) return false;
    return uint32_t(int32_t(At<int8_t>(record_ + kMoveByte)) - 27) > 1;
  }
  bool TakesTheRestart() { return pes::Call<bool>(s_, pes_fn_140A3C8F0, match_, me_); }
  int32_t RestartKind() const { return At<int32_t>(match_ + kRestartKind); }
  float DistanceToReceiver() {
    const uint64_t his = Motion(Receiver());
    const auto &a = At<pes::carrier::Vec3>(motion_ + pes::carrier::kMotionPosition), &b = At<pes::carrier::Vec3>(his + pes::carrier::kMotionPosition);
    const float z = a.z - b.z, x = a.x - b.x;
    return pes::Call<float>(s_, pes_fn_1415A1780, z * z + x * x);
  }

 private:
  uint64_t Motion(uint32_t man) { return pes::Call<uint64_t>(s_, pes_fn_140A48A10, pes::carrier::Main(), man); }

  PesState& s_;
  const uint64_t with_;
  const uint32_t me_;
  const uint64_t match_, motion_, record_;
};

class Command {
 public:
  explicit Command(PesState& s) : s_(s), at_(s.gpr[RCX]), answer_(s.gpr[RDX]), thought_(s.gpr[R8]) {}
  void FillFor1() { Hand(pes_fn_14210F090); }
  void FillForAPass() { Hand(pes_fn_14210EE00); }
  void FillFor3() { Hand(pes_fn_14210E880); }
  void FillFor4() { Hand(pes_fn_14210ECA0); }
  void Kind(uint32_t kind) { s_.wr(at_ + 0x04, kind, 4); }
  void Float18(float v) { s_.wr(at_ + 0x18, std::bit_cast<uint32_t>(v), 4); }
  void Value18() { s_.wr(at_ + 0x18, Value(), 4); }
  void Receiver1C() { s_.wr(at_ + 0x1C, At<uint32_t>(thought_), 4); }  // a pass is entered with (command, thought, with): the third is `with`
  void Set20(uint8_t v) { s_.wr(at_ + 0x20, v, 1); }
  void Or21(uint8_t bit) { s_.wr(at_ + 0x21, uint8_t(At<uint8_t>(at_ + 0x21) | bit), 1); }
  void Nobody1C() { s_.wr(at_ + 0x1C, 255, 4); }
  void Clear20() { s_.wr(at_ + 0x20, 0, 2); }
  void Value1C() { s_.wr(at_ + 0x1C, Value(), 4); }
  void Nobody4C() { s_.wr(at_ + 0x4C, 255, 4); }
  void Flag55() { s_.wr(at_ + 0x55, 1, 1); }
  void Flag56() { s_.wr(at_ + 0x56, 1, 1); }

 private:
  uint32_t Value() const { return At<uint32_t>(answer_ + kAnswerValue); }
  // PES jumps there: (command, thought, the answer past its first eight bytes), on the stack as it was.
  void Hand(void (*function)(PesState&)) {
    s_.gpr[RDX] = thought_, s_.gpr[R8] = answer_ + kAnswerValue;
    function(s_);
  }

  PesState& s_;
  const uint64_t at_, answer_, thought_;
};

// (the command, the answer, what he knows)
void CommandFromAnswer(PesState& s) {
  Command command(s);
  pes::answer_command::Write(command, At<uint32_t>(s.gpr[RDX]));
}

// (the command, what he knows, what came with the answer)
void CommandForAPass(PesState& s) {
  const uint64_t entry = s.gpr[4], thought = s.gpr[RDX], with = s.gpr[R8];
  Command command(s);
  s.gpr[4] = entry - kPassFrame;
  Taker me(s, thought, with);
  pes::answer_command::WritePass(command, me);
  s.gpr[4] = entry;
}

}  // namespace

PES_REPLACE(14210EE00, CommandForAPass, {s.gpr[RCX], kCommandBytes})
PES_REPLACE(14210E790, CommandFromAnswer, {s.gpr[RCX], kCommandBytes})
