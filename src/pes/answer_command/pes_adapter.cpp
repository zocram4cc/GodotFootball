// Between PES's match and answer_command.hpp (0x14210E790). Four kinds of answer have functions of their own, which stay translated.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "answer_command.hpp"

#define PES_FUNCTIONS(X) X(14210F090) X(14210EE00) X(14210E880) X(14210ECA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;

enum { RCX = 1, RDX = 2, R8 = 8 };
constexpr uint64_t kCommandBytes = 0x58, kAnswerValue = 8;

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

}  // namespace

PES_REPLACE(14210E790, CommandFromAnswer, {s.gpr[RCX], kCommandBytes})
