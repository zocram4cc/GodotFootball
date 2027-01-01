// Between PES's match and sides.hpp: are the noted target and a place on opposite sides of a man (0x1405AC610).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "sides.hpp"

#define PES_FUNCTIONS(X) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kAnalysisTargetAcross = 0x24834, kMotionAcross = 0x564;

// (the record, the man, the place) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX], place = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const float his = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionAcross);
  const float target = At<float>(At<uint64_t>(record + kTeamsAnalysis) + kAnalysisTargetAcross);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = pes::either_side_of_him::Are(his, target, At<float>(place + 8));
}

}  // namespace

PES_REPLACE_ANSWERS(1405AC610, Test, 1)
