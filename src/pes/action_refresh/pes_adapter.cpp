// PES 0x1409F1F20 (asked by 0x1409F20C0): a man's record of what he is doing made anew from the one before. The parts are filled by PES's own
// functions; written here are their order and the few fields set in between.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(140A851F0) X(140A627E0) X(140A6E6B0) X(1409F44B0) X(140A6E0D0) X(140A6E320) X(1409F4A30) X(1409F4580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kRecordBytes = 0x880, kOldPart = 0x874;
constexpr int32_t kAction18 = 18, kActionInstead = 4, kWith14 = 14;  // OPEN

void CopyPoint(uint64_t to, uint64_t from) {
  At<uint32_t>(to) = At<uint32_t>(from);
  At<uint32_t>(to + 4) = At<uint32_t>(from + 4);
  At<uint32_t>(to + 8) = At<uint32_t>(from + 8);
}

void Refresh(PesState& s, uint64_t out, uint64_t context, uint64_t old, uint64_t man, uint64_t sixth, uint8_t seventh) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const int32_t index = At<int32_t>(context + 4);
  const uint32_t side = index >= 11 && index < 22;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), side);
  CallFromPesFrame(s, pes_fn_140A851F0, out, man, At<uint64_t>(main() + kMainBall), old + kOldPart);
  At<uint8_t>(out + 0x878) = At<uint8_t>(team + kTeamHasTheBall) != 0;
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, At<uint64_t>(context + 0x38), 0);
  At<uint8_t>(out + 0x879) = At<uint32_t>(context + 4) == carrier;
  At<uint8_t>(out + 0x5C4) = At<uint8_t>(old + 0x197E);
  if (At<float>(out + 0x30) < 0.0f) CopyPoint(out + 0x2C, man + 0x5F8);
  if (At<int32_t>(out) == 0 && CallFromPesFrame<bool>(s, pes_fn_140A6E6B0, man)) CopyPoint(out + 0x14, man + 0x5EC);
  CallFromPesFrame(s, pes_fn_1409F44B0, context, old, out);
  CallFromPesFrame(s, pes_fn_140A6E0D0, At<uint32_t>(out + 4));
  if (At<int32_t>(out + 4) == kAction18 && At<int32_t>(out + 0x844) == kWith14) At<int32_t>(out + 4) = kActionInstead;
  if (CallFromPesFrame<bool>(s, pes_fn_140A6E320, At<uint32_t>(out + 4))) return;
  if (CallFromPesFrame<bool>(s, pes_fn_1409F4A30, context, old, out)) return;
  CallFromPesFrame(s, pes_fn_1409F4580, context, old, out, man, sixth, seventh);
}
// (out, context, old, man, sixth, seventh) -> out
void AskRefresh(PesState& s) {
  constexpr uint64_t kBelow = 0x58;  // three registers and 64 bytes
  const uint64_t out = s.gpr[RCX], context = s.gpr[RDX], old = s.gpr[R8];
  const uint64_t man = s.rd(s.gpr[RSP] + 0x28, 8), sixth = s.rd(s.gpr[RSP] + 0x30, 8);
  const uint8_t seventh = uint8_t(s.rd(s.gpr[RSP] + 0x38, 1));
  s.gpr[RSP] -= kBelow;
  Refresh(s, out, context, old, man, sixth, seventh);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F1F20, AskRefresh, 8, {s.gpr[RCX], kRecordBytes})
