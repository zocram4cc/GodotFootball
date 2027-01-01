// 0x140631CB0 (rcx passed on, rdx the context, r8 the cover's record): who takes the two places to the sides. The one away from the ball's side is
// filled first; a place still held by a man of the second side is then looked for again. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_14062E240(PesState& s);
void pes_fn_14062D9A0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kContextSide = 0x10, kAnalysisOfMatchAi = 0x18, kBallZ = 0x24834, kTeamForward = 0x254;
constexpr uint64_t kRecordPlaces = 0x14, kRecordMask = 0x34;
constexpr uint32_t kNobody = 0xFF;
constexpr uint64_t kStack = 0x38;

void Fill(PesState& s, uint64_t cover, uint64_t context, uint64_t record) {
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(context + kContextSide));
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(context) + kAnalysisOfMatchAi);
  const uint8_t mask = At<uint8_t>(record + kRecordMask);
  const uint32_t ballSide = 0.0f > float(At<int8_t>(team + kTeamForward)) * At<float>(analysis + kBallZ) ? 1 : 0;
  const uint32_t places[2] = {ballSide ^ 1, ballSide};
  const auto take = [&](uint32_t place, void (*search)(PesState&)) {
    const uint32_t man = CallFromPesFrame<uint32_t>(s, search, cover, context, record, place);
    if (man != kNobody) At<uint32_t>(record + kRecordPlaces + 4 * place) = man;
  };
  for (const uint32_t place : places)
    if (mask >> place & 1) take(place, pes_fn_14062E240);
  for (const uint32_t place : places)
    if (At<int32_t>(record + kRecordPlaces + 4 * place) >= kTeamSize) take(place, pes_fn_14062D9A0);
}

void CoverSides(PesState& s) {
  const uint64_t cover = s.gpr[RCX], context = s.gpr[RDX], record = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  Fill(s, cover, context, record);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140631CB0, CoverSides, {s.gpr[R8] + kRecordPlaces, 12})
