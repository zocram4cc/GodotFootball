// Between PES's match and rules.hpp: 0x140926B00, asked by 0x140925470.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140927360) X(140926E40) X(140926EF0) X(140926690) X(140926C90) X(1409266E0) X(1409270F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::kind_choice::Handler;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kKind = 0x11B0, kAnswered = 0x7C9, kCleared = 0x7CB, kClearedToo = 0x7CD;

bool Handle(PesState& s, uint64_t object, uint64_t record, uint64_t third, uint64_t fourth) {
  switch (pes::kind_choice::Of(At<uint8_t>(record + kKind))) {
    case Handler::k927360: CallFromPesFrame(s, pes_fn_140927360, object, record, third, fourth); break;
    case Handler::k926E40: CallFromPesFrame(s, pes_fn_140926E40, object, record, fourth, fourth); break;
    case Handler::k926EF0: CallFromPesFrame(s, pes_fn_140926EF0, object, record, third, fourth); break;
    case Handler::k926690: CallFromPesFrame(s, pes_fn_140926690, object, fourth, third, fourth); break;
    case Handler::k926C90: CallFromPesFrame(s, pes_fn_140926C90, object, record, third, fourth); break;
    case Handler::k9266E0: CallFromPesFrame(s, pes_fn_1409266E0, object, record, fourth, fourth); break;
    case Handler::k9270F0:
      if (CallFromPesFrame<bool>(s, pes_fn_1409270F0, object, record, third, fourth)) break;
      At<uint8_t>(object + kCleared) = 0;
      At<uint8_t>(object + kClearedToo) = 0;
      At<uint8_t>(object + kAnswered) = 1;
      return true;
    case Handler::kNone: At<uint8_t>(object + kAnswered) = 0; break;
  }
  return false;
}

void Choose(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint64_t object = s.gpr[RCX], record = s.gpr[RDX], third = s.gpr[R8], fourth = s.gpr[R9];
  if (!record || !third) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RSP] -= kBelow;
  const bool answer = Handle(s, object, record, third, fourth);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140926B00, Choose, 1, {s.gpr[RCX] + kAnswered, 1}, {s.gpr[RCX] + kCleared, 1}, {s.gpr[RCX] + kClearedToo, 1})
