// 0x140923CF0 (edx a man, r8 -> an event's kind byte, r9 the tally): at an event of kind 0x10 (top bit aside, below 0xF8), one is counted when no
// man of his side on the pitch is in state 0x2D. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMainMatch = 0x270, kTeamStates = 0xA2A0, kTally = 0x588;
constexpr uint8_t kKindLimit = 0xF8, kKindMask = 0x7F, kKind = 0x10;
constexpr int32_t kState = 0x2D;
constexpr uint64_t kStack = 0x28;

void Count(PesState& s, int32_t player, uint64_t event, uint64_t tally) {
  const uint8_t kind = At<uint8_t>(event);
  if (kind >= kKindLimit || (kind & kKindMask) != kKind) return;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const int side = player >= kTeamSize && player < int32_t(kPlayers);
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  for (int man = 0; man < kTeamSize; ++man) {
    const int which = side * kTeamSize + man;
    if ((uint32_t(which) <= 21 && At<uint8_t>(match + kMatchOnPitch + which)) && At<int32_t>(team + kTeamStates + 4 * man) == kState) return;
  }
  ++At<int32_t>(tally + kTally);
}

void Unattended(PesState& s) {
  const int32_t player = int32_t(s.gpr[RDX]);
  const uint64_t event = s.gpr[R8], tally = s.gpr[R9], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  Count(s, player, event, tally);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140923CF0, Unattended, {s.gpr[R9] + kTally, 4})
