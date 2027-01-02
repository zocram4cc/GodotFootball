// Eight short functions. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

void pes_fn_1405FEE00(PesState& s);

namespace {

using pes::At;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBarred = 0x78, kKind = 0x2D0, kShare = 0x2D8, kValue = 0x1C, kFlag = 0x20, kSecondValue = 0x24, kPointer = 0x30;
constexpr float kShareNeeded = 0.5f;
// The kinds (2..29) for which 0x1405FEE00 is asked at all, a bit each from kind 2 on. OPEN what the kinds are.
constexpr uint32_t kAskedKinds = 1u << 0 | 1u << 2 | 1u << 3 | 1u << 5 | 1u << 6 | 1u << 9 | 1u << 14 | 1u << 16 | 1u << 17 | 1u << 20 |
                                 1u << 24 | 1u << 25 | 1u << 27;
constexpr uint64_t kEmptyText = 0x1425CEF62;  // an empty string of PES's image
constexpr uint64_t kStack = 0x28;

// 0x1405FE670 (rcx an object): whether 0x1405FEE00 says yes, asked only for some kinds and with the share at +0x2D8 high enough.
void Asked(PesState& s) {
  const uint64_t object = s.gpr[RCX], entry = s.gpr[RSP];
  bool answer = false;
  if (At<uint8_t>(object + kBarred) == 0 && !(kShareNeeded > At<float>(object + kShare))) {
    const uint32_t kind = At<uint32_t>(object + kKind) - 2;
    if (kind <= 27 && (kAskedKinds >> kind & 1)) {
      s.gpr[RSP] = entry - kStack;
      answer = pes::CallFromPesFrame<bool>(s, pes_fn_1405FEE00, object, s.gpr[RDX], s.gpr[R8], s.gpr[R9]);  // PES passes these along
      s.gpr[RSP] = entry;
    }
  }
  s.gpr[RAX] = answer;
}

// 0x140600DB0, 0x140600DC0, 0x140600DD0: setters.
void SetValueAndFlag(PesState& s) {
  At<uint32_t>(s.gpr[RCX] + kValue) = uint32_t(s.gpr[RDX]);
  At<uint8_t>(s.gpr[RCX] + kFlag) = uint8_t(s.gpr[R8]);
}
void SetPointer(PesState& s) { At<uint64_t>(s.gpr[RCX] + kPointer) = s.gpr[RDX]; }
void SetSecondValue(PesState& s) { At<uint32_t>(s.gpr[RCX] + kSecondValue) = uint32_t(s.gpr[RDX]); }

// 0x14063C980, 0x14063C9A0, 0x14063C9B0, 0x14063C9E0.
void EmptyText(PesState& s) { s.gpr[RAX] = kEmptyText; }
void IsSixteen(PesState& s) { s.gpr[RAX] = uint32_t(s.gpr[RCX]) == 16; }
void IsSeventeen(PesState& s) { s.gpr[RAX] = uint32_t(s.gpr[RCX]) == 17; }
void IsNothing(PesState& s) { s.gpr[RAX] = uint32_t(s.gpr[RCX]) == 0; }

}  // namespace

PES_REPLACE_ANSWERS(1405FE670, Asked, 1)
PES_REPLACE(140600DB0, SetValueAndFlag, {s.gpr[RCX] + kValue, 5})
PES_REPLACE(140600DC0, SetPointer, {s.gpr[RCX] + kPointer, 8})
PES_REPLACE(140600DD0, SetSecondValue, {s.gpr[RCX] + kSecondValue, 4})
PES_REPLACE_ANSWERS(14063C980, EmptyText, 8)
PES_REPLACE_ANSWERS(14063C9A0, IsSixteen, 1)
PES_REPLACE_ANSWERS(14063C9B0, IsSeventeen, 1)
PES_REPLACE_ANSWERS(14063C9E0, IsNothing, 1)
