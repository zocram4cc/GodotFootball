// 0x140A6BF50: (match) -> whether play goes on: phases 1 and 3; phase 2 with +0x11D4 set, or with byte +0x11B0 at 22 unless 0x140A866E0 says no.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A489C0) X(140A866E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kBelow = 0x28;
constexpr uint64_t kMatchPlay = 0x116C, kSetPlayField = 0x11D4, kSetPlayKind = 0x11B0, kAskedOf = 0x388;
constexpr uint8_t kTheKind = 22;

bool GoesOn(PesState& s, uint64_t match) {
  const int32_t phase = At<int32_t>(match + kMatchPlay);
  if (phase == 1 || phase == 3) return true;
  if (phase != 2) return false;
  if (At<int32_t>(match + kSetPlayField) != 0) return true;
  if (At<uint8_t>(match + kSetPlayKind) != kTheKind) return false;
  const uint64_t other = CallFromPesFrame<uint64_t>(s, pes_fn_140A489C0, match);
  return !CallFromPesFrame<bool>(s, pes_fn_140A866E0, At<uint64_t>(other + kAskedOf));
}

void PlayGoesOn(PesState& s) {
  const uint64_t match = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const bool on = GoesOn(s, match);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = on;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6BF50, PlayGoesOn, 1)
