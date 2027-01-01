// Between PES's match and line.hpp: 0x140599E90(match ai, side, unknown, frames), a float.
#include <bit>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "line.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140599D90) X(140A48A30) X(14063FBC0) X(1405969B0) X(1405997F0) X(140597FF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::furthest_line;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kContextAnalysis = 0x18, kAnalysisBallUp = 0x2482C, kTeamDirection = 0x254;

float Line(PesState& s, uint64_t context, int32_t side, uint32_t unknown, uint32_t frames) {
  float line = CallFromPesFrame<float>(s, pes_fn_140599D90, context, side, unknown, frames);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float direction = float(At<int8_t>(team + kTeamDirection));
  const uint64_t first = s.gpr[RSP] + 0x78, second = s.gpr[RSP] + 0x88, spot = s.gpr[RSP] + 0x20;  // in PES's stack frame
  At<uint32_t>(first) = 0xFF;
  At<uint32_t>(second) = 0xFF;
  const int opposite = uint32_t(side) <= 1 ? int(side == 0) : 0;
  CallFromPesFrame(s, pes_fn_14063FBC0, context, opposite, first, second);  // two of theirs
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const uint32_t asked = CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, context, side);
  if (frames == 0) frames = CallFromPesFrame<uint32_t>(s, pes_fn_1405997F0, context, unknown, asked);
  if (At<uint32_t>(first) < uint32_t(kPes.players)) {
    CallFromPesFrame(s, pes_fn_140597FF0, spot, context, At<uint32_t>(first), frames);
    line = FurtherOfBallAnd(At<float>(spot), At<float>(analysis + kAnalysisBallUp), direction);
  }
  if (At<uint32_t>(second) < uint32_t(kPes.players)) {
    CallFromPesFrame(s, pes_fn_140597FF0, spot, context, At<uint32_t>(second), frames);
    line = WithSecond(line, At<float>(spot), At<float>(analysis + kAnalysisBallUp), direction);
  }
  return line;
}

void FurthestLine(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint32_t unknown = uint32_t(s.gpr[R8]), frames = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x68;  // PES's stack at its calls
  const float line = Line(s, context, side, unknown, frames);
  s.gpr[RSP] += 0x68;
  s.xmm[0][0] = std::bit_cast<uint32_t>(line);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140599E90, FurthestLine, {s.gpr[RCX], 8})
