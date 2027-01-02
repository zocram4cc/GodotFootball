// Between PES's match and answers.hpp. The functions that only pass on keep the registers they were given, as PES does.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "answers.hpp"

#define PES_FUNCTIONS(X) \
  X(14050D280) X(1408C4FF0) X(140A3AC20) X(140A3AE30) X(140A55CF0) X(140A71500) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::short_answers;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// A call from `depth` below our entry with the registers as they stand.
void Pass(PesState& s, void (*function)(PesState&), uint64_t entry, uint64_t depth) {
  s.gpr[RSP] = entry - depth - 8;
  function(s);
  s.gpr[RSP] = entry;
}

void HoldTicksReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - 0x28;
  const float ticks_per_s = CallFromPesFrame<float>(s, pes_fn_141E532D0);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = HoldTicks(ticks_per_s);
}

// 0x14050D250: 0x14050D280 with the restart's taker as a fifth argument; answers its own first argument.
void WithTheTakerReplaced(PesState& s) {
  constexpr uint64_t kFrame = 0x38, kFifth = 0x20, kMatchTaker = 0x173C;
  const uint64_t entry = s.gpr[RSP], first = s.gpr[RCX];
  At<uint32_t>(entry - kFrame + kFifth) = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTaker);
  Pass(s, pes_fn_14050D280, entry, kFrame);
  s.gpr[RAX] = first;
}

// 0x140520350: 0x140A3AE30 of the two first arguments, then on to 0x140A3AC20 (a, b, that, c), from the caller's own depth.
void MayChangeReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], a = s.gpr[RCX], b = s.gpr[RDX], c = s.gpr[R8];
  Pass(s, pes_fn_140A3AE30, entry, 0x28);
  s.gpr[RCX] = a;
  s.gpr[RDX] = b;
  s.gpr[R8] = s.gpr[RAX];
  s.gpr[R9] = c;
  pes_fn_140A3AC20(s);
}

void BySettingReplaced(PesState& s) {
  constexpr uint64_t kFrame = 0x28, kMainPads = 0x180, kSelfNumber = 0x08, kSelfObject = 0x370, kPart = 36360, kSetting = 0xA290;
  const uint64_t entry = s.gpr[RSP], self = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  const bool asks = CallFromPesFrame<bool>(s, pes_fn_140A55CF0, At<uint64_t>(Main() + kMainPads), At<uint32_t>(self + kSelfNumber));
  s.gpr[RSP] = entry;
  if (asks) {
    s.gpr[RCX] = At<uint64_t>(self + kSelfObject) + kPart;
    pes_fn_1408C4FF0(s);
    return;
  }
  s.gpr[RAX] = BySetting(At<uint8_t>(At<uint64_t>(self + kSelfObject) + kSetting));
}

// 0x1405293E0: how far (the square PES keeps) a man stands from the one whose record 0x140A71500 gives; 0 for nobody.
void KeptDistanceReplaced(PesState& s) {
  constexpr uint64_t kFrame = 0x28, kPlace = 0xB2, kEntryBytes = 8;
  const uint64_t entry = s.gpr[RSP];
  const int64_t man = int32_t(uint32_t(s.gpr[R8]));
  Pass(s, pes_fn_140A71500, entry, kFrame);
  const uint64_t record = s.gpr[RAX];
  float kept = 0.f;
  if (uint32_t(man) <= 21) {
    const uint64_t first = man < kTeamSize ? 0 : kTeamSize;
    kept = At<float>(record + (first + At<uint8_t>(record + man + kPlace)) * kEntryBytes + 4);
  }
  s.set_x_f32(0, kept);
}

}  // namespace

PES_REPLACE_ANSWERS(14050CD70, HoldTicksReplaced, 2)
PES_REPLACE_ANSWERS(14050D250, WithTheTakerReplaced, 8)
PES_REPLACE_ANSWERS(140520350, MayChangeReplaced, 1)
PES_REPLACE_ANSWERS(140520DE0, BySettingReplaced, 4)
PES_REPLACE_ANSWERS_A_FLOAT(1405293E0, KeptDistanceReplaced)
