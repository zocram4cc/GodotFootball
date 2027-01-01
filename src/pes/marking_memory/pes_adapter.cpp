// Between PES's match and rules.hpp: four small functions of the marking.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A428C0) X(140A40820) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::marking_memory;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;                                  // PES's stack below its caller's
constexpr uint64_t kTeamPressers = 0xB8A4, kTeamRoles = 0xA2A0;
constexpr uint64_t kRecordManWords = 0xB88C, kRecordTable = 0x14B, kRecordSide = 0x10;
constexpr uint32_t kRoleCancelled = 0x36;
constexpr uint64_t kMatchRestartKind = 0x1554;

// (-, a side) -> how many of it press (0x140529430).
void HowManyPress(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int side = static_cast<int32_t>(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const int32_t kept = At<int32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, touch::Main(), side) + kTeamPressers);
  const uint64_t match = touch::Match();
  s.gpr[RSP] = entry;
  s.gpr[RAX] = static_cast<uint32_t>(
      PressCount(kept, At<int32_t>(match + touch::kMatchPlay) == touch::kGoesOn, At<int32_t>(match + kMatchRestartKind)));
}

// (a record, a man of the first eleven) -> the word kept for him (0x140529C00).
void HisWord(PesState& s) {
  const int32_t man = static_cast<int32_t>(s.gpr[RDX]);
  s.gpr[RAX] = man < kMenOfASide ? At<uint16_t>(s.gpr[RCX] + int64_t{man} * 2 + kRecordManWords) : 0;
}

// (a record, three places in a side) -> the byte for the three (0x140529CF0).
void ByteForThree(PesState& s) {
  const int place = TablePlace(uint8_t(s.gpr[RDX]), uint8_t(s.gpr[R8]), uint8_t(s.gpr[R9]));
  s.gpr[RAX] = place < 0 ? 0 : At<uint8_t>(s.gpr[RCX] + kRecordTable + place);
}

// (the record of a side, the orders) -> every man's order reset to nobody, and the role 0x36 taken away (0x14052F460).
void TakeTheRoleAway(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t record = s.gpr[RCX], orders = s.gpr[RDX];
  s.gpr[RSP] = entry - kFrame;
  for (int place = 0; place < kMenOfASide; ++place) {
    CallFromPesFrame<void>(s, pes_fn_140A428C0, orders, place, uint32_t{0xFF});
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, touch::Main(), At<uint32_t>(record + kRecordSide));
    if (At<uint32_t>(team + kTeamRoles + place * 4) == kRoleCancelled) CallFromPesFrame<void>(s, pes_fn_140A40820, orders, place);
  }
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140529430, HowManyPress, 4)
PES_REPLACE_ANSWERS(140529C00, HisWord, 4)
PES_REPLACE_ANSWERS(140529CF0, ByteForThree, 1)
PES_REPLACE_ORDERS(14052F460, TakeTheRoleAway)
