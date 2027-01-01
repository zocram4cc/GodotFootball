// Between PES's match and the question whether a man's slot is good enough (0x140592FD0, asked by 0x14059BA60). The others' values in the slots
// around must not be far below his; a man of the forward lines near a spot by their box, with the ball near it too, needs no such thing.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) \
  X(1405A5EB0) X(1405A5240) X(140A48A30) X(140599D90) X(140A71990) X(140A48A10) X(140A7B2C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;
using pes::CallFromPesFrame;
using pes::arrival_slot::kPes;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kTeamLineOfMan = 0xC48 + 0x3FB8, kAnalysisSlots = 0x25378;

bool IsGood(PesState& s, uint64_t self, uint32_t man, uint8_t slot, uint8_t value, bool only_when_stopped) {
  const uint64_t analysis = At<uint64_t>(self + 0x18);
  const uint32_t side = int32_t(man) >= 11 && int32_t(man) < 22;
  uint8_t least = kPes.least, around = kPes.around;
  if (CallFromPesFrame<bool>(s, pes_fn_1405A5EB0, self, man) || CallFromPesFrame<bool>(s, pes_fn_1405A5240, self, side)) {
    least = kPes.least_when_special;
    around = kPes.around_when_special;
  }
  if (value < least) return false;

  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t match = At<uint64_t>(main + kMainMatch);
  const bool stopped = At<int32_t>(match + kMatchPlay) != kInPlay && At<int32_t>(match + 0x11D4) == 2;
  const uint32_t mine = man <= 21 ? man % 11 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main, side);
  const int32_t line = At<int32_t>(team + kTeamLineOfMan + (mine < 11 ? uint64_t(mine) * 4 : 0));

  if (line >= kPes.from_line && (!only_when_stopped || stopped)) {
    const int8_t forward = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side) + kTeamForward);
    const uint64_t field = At<uint64_t>(At<uint64_t>(kMatchMain) + kMainField);
    const float box = At<float>(field + 0x18), half_width = At<float>(field + 4);
    const float x = CallFromPesFrame<float>(s, pes_fn_140599D90, self);
    const float z = CallFromPesFrame<float>(s, pes_fn_140A71990, half_width, uint32_t(slot));
    if (!(float(forward) * x <= box - kPes.box_short_m)) {
      const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man) + kMotionPosition;
      const float mx = At<float>(place) - x, mz = At<float>(place + 8) - z;
      const uint64_t ball = At<uint64_t>(self + 0x18) + kAnalysisBall;
      const float bx = At<float>(ball) - x, bz = At<float>(ball + 8) - z;
      if (!(kPes.near_m2 <= mz * mz + mx * mx) && kPes.near_m2 > bz * bz + bx * bx) return true;
    }
  }

  const uint8_t spare = uint8_t(value - least);
  uint8_t k = 0;
  do {
    const uint8_t step = uint8_t(k + 1);
    const auto too_low = [&](uint8_t at) {
      const uint8_t theirs =
          At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A7B2C0, analysis + kAnalysisSlots, side ^ 1, uint32_t(at)));
      if (theirs >= spare) return false;
      return (k == 0 && theirs < kPes.other_at_the_slot) || (k >= 1 && theirs < kPes.other_beside_it);
    };
    if (slot >= step && too_low(uint8_t(slot - step))) return false;
    if (uint8_t(slot + step) <= kPes.last_slot && too_low(uint8_t(slot + step))) return false;
    k = step;
  } while (k < around);
  return true;
}
// (self, man, slot, value, only when stopped)
void AskIsGood(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // seven registers and 0x50 bytes
  const uint64_t self = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint8_t slot = uint8_t(s.gpr[R8]), value = uint8_t(s.gpr[R9]);
  const bool only_when_stopped = uint8_t(s.rd(s.gpr[RSP] + 0x28, 1)) != 0;
  s.gpr[RSP] -= kBelow;
  const bool good = IsGood(s, self, man, slot, value, only_when_stopped);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = good;
}

}  // namespace

PES_REPLACE_ANSWERS(140592FD0, AskIsGood, 1)
