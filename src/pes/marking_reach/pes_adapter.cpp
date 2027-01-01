// PES's 0x140529330: (the match's AI, the marking side, the man marked) -> the reach in xmm0.
#include <bit>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "reach.hpp"

#define PES_FUNCTIONS(X) X(140A63950) X(140A48A30) X(14062C400) X(140529430)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::marking_reach;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kTeamsPickedMan = 0xB8D0;  // OPEN who picks him

// Asked in this order, the first yes gives the long reach.
float Reach(PesState& s, uint64_t match_ai, uint32_t side, uint32_t his) {
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, match_ai, side, kOrderOfSide, kAnySubject)) return kLong_m;
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, match_ai, side, kOrderOnHim, his)) return kLong_m;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  if (At<uint32_t>(team + kTeamsPickedMan) == his) return kLong_m;
  if (CallFromPesFrame<bool>(s, pes_fn_14062C400, match_ai, his)) return kLong_m;
  return CallFromPesFrame<int32_t>(s, pes_fn_140529430, match_ai, side) >= kEnough ? kLong_m : kShort_m;  // OPEN what it counts
}

void MarkingReach(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t side = uint32_t(s.gpr[RDX]), his = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x28;
  const float reach = Reach(s, match_ai, side, his);
  s.gpr[RSP] += 0x28;
  s.xmm[0][0] = std::bit_cast<uint32_t>(reach);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140529330, MarkingReach)
