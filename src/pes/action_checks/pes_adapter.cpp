// Five short ones of the 0x1406xxxxx actions.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(1405FFD60) X(140605180) X(140605570) X(140604A00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// 0x1405D06C0: (out, degrees) -> out, the angle brought within a turn.
void WithinATurn(PesState& s) {
  float degrees = s.x_f32(1);
  if (!(0.0f <= degrees)) degrees += 360.0f;
  else if (!(degrees < 360.0f)) degrees -= 360.0f;
  At<float>(s.gpr[RCX]) = degrees;
  s.gpr[RAX] = s.gpr[RCX];
}

// 0x140600620: (action) -> whether 0x1405FFD60 may be and is true of it: not held (+0x77), under way (one of three parts of it), and of kind
// 7, 9, 14, 15, 20, 21, 22 or 28.
void OfTheKinds(PesState& s) {
  const uint64_t action = s.gpr[RCX];
  constexpr uint32_t kKinds = 1u << 0 | 1u << 2 | 1u << 7 | 1u << 8 | 1u << 13 | 1u << 14 | 1u << 15 | 1u << 21;  // from kind 7
  bool yes = false;
  if (At<uint8_t>(action + 0x77) == 0 &&
      (0.1599999964237213f > At<float>(action + 0x2D8) || At<float>(action + 0x2DC) > 0.5f || !(At<float>(action + 0x2E0) <= 0.5f))) {
    const uint32_t k = At<uint32_t>(action + 0x2D0) - 7;
    if (k <= 21 && (kKinds >> k & 1)) {
      constexpr uint64_t kBelow = 0x28;
      s.gpr[RSP] -= kBelow;
      yes = CallFromPesFrame<bool>(s, pes_fn_1405FFD60, action, s.gpr[RDX], s.gpr[R8], s.gpr[R9]);
      s.gpr[RSP] += kBelow;
    }
  }
  s.gpr[RAX] = yes;
}

// 0x140600D30: (record, what, a, b, c) -> record, made ready.
void Ready(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  At<uint64_t>(record + 0x10) = s.rd(s.gpr[RSP] + 0x28, 8);
  At<uint32_t>(record + 0x24) = 0;
  At<uint8_t>(record + 0x28) = 0;
  At<uint64_t>(record + 0x30) = 0;
  At<uint64_t>(record + 0x38) = 0;
  At<uint64_t>(record + 0x40) = 0;
  At<uint64_t>(record) = s.gpr[R8];
  At<uint64_t>(record + 0x8) = s.gpr[R9];
  At<uint32_t>(record + 0x18) = uint32_t(s.gpr[RDX]);
  At<uint32_t>(record + 0x1C) = 255;
  At<uint8_t>(record + 0x20) = 0;
  s.gpr[RAX] = record;
}

// 0x140600E30: (table, i) -> its i-th of 126 words, else 0.
void WordOf(PesState& s) {
  const uint32_t i = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = i < 126 ? At<uint32_t>(s.gpr[RCX] + uint64_t(i) * 4) : 0;
}

// 0x1406049B0: (actor, what, whether the other way) -> what 0x140605180 says the other way; else yes if 0x140605570, else 0x140604A00.
void OneOfTwoWays(PesState& s) {
  if (uint8_t(s.gpr[R8]) != 0) return pes_fn_140605180(s);
  const uint64_t actor = s.gpr[RCX], what = s.gpr[RDX];
  constexpr uint64_t kBelow = 0x28;
  s.gpr[RSP] -= kBelow;
  const bool yes = CallFromPesFrame<bool>(s, pes_fn_140605570, actor, what, s.gpr[R8], s.gpr[R9]);
  s.gpr[RSP] += kBelow;
  if (yes) {
    s.gpr[RAX] = 1;
    return;
  }
  s.gpr[RCX] = actor;
  s.gpr[RDX] = what;
  pes_fn_140604A00(s);
}

}  // namespace

PES_REPLACE_ANSWERS(1405D06C0, WithinATurn, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(140600620, OfTheKinds, 1)
PES_REPLACE_ANSWERS(140600D30, Ready, 8, {s.gpr[RCX], 0x48})
PES_REPLACE_ANSWERS(140600E30, WordOf, 4)
PES_REPLACE_ANSWERS(1406049B0, OneOfTwoWays, 1)
