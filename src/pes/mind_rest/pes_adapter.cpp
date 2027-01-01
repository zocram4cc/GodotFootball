// 0x140927360 (mind, the match's clock): what a man's mind does instead of a think in certain states of the match; asked by 0x140926B00. No rule of
// play: it marks the mind, and in the states 2 and 4 of clock + 0x1168 sets it to PES's sixth plan.
#include <cstdint>

#include "../defence_match.hpp"

#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140930620) X(1408BFA40) X(14092AD40) X(140924300) X(1408BFCB0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr int kPlan = 6;  // also the first word of what is written at + 0x1A458

void Rest(PesState& s, uint64_t mind, uint64_t clock) {
  if (At<uint8_t>(clock + 0x11C3) == 1) At<uint8_t>(mind + 0x7CD) = 1;
  At<uint8_t>(mind + 0x7C9) = At<uint8_t>(mind + 0x7CD) != 0;
  Call(s, pes_fn_140930620, mind, clock);
  Call(s, pes_fn_1408BFA40, mind, 0);
  const int32_t state = At<int32_t>(clock + 0x1168);
  if (state == 2 || state == 4) {
    At<uint32_t>(mind + 0x1A480) = 0;
    At<uint64_t>(mind + 0x1A458) = kPlan;
    const uint64_t word = s.gpr[RSP] + 0x28;  // in PES's frame: the two upper bytes are what its stack had there
    At<uint16_t>(word) = 0;
    At<uint32_t>(mind + 0x1A460) = At<uint32_t>(word);
    Call(s, pes_fn_14092AD40, mind, kPlan);
    Call(s, pes_fn_140924300, mind);
    Call(s, pes_fn_1408BFCB0, mind, mind + 0x1A474);
  }
  At<Vec3>(mind + 0xACAC) = At<Vec3>(mind + 0x624);
}

void InsteadOfAThink(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // a register and 0x40 bytes
  const uint64_t mind = s.gpr[RCX], clock = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  Rest(s, mind, clock);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140927360, InsteadOfAThink, {s.gpr[RCX] + 0x1A458, 12}, {s.gpr[RCX] + 0x1A480, 4}, {s.gpr[RCX] + 0xACAC, 12}, {s.gpr[RCX] + 0x7C9, 5})
