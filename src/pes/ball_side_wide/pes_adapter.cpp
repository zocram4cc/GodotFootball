// Between PES's match and wide.hpp. 0x140529E50: (record, man) -> whether. The record: the teams at +0, its side at +0x10.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "wide.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kBelow = 0x38;  // one register and 0x30 bytes
constexpr uint64_t kSideOfRecord = 0x10, kAnalysisOfMatchAi = 0x18, kAnalysisBallZ = 0x24834, kMainPitch = 0x2AA8, kPitchInnerWidth = 0x1C,
                   kTeamStates87D0 = 0x87D0, kTeamRoles = 0x4C00, kBodyZ = 0x564;

bool Answer(PesState& s, uint64_t record, uint32_t man) {
  using namespace pes::ball_side_wide;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<int32_t>(record + kSideOfRecord));
  const uint32_t k = man <= 21 ? man % 11 : 0;
  if (At<int32_t>(team + kTeamStates87D0 + 8 * k) == kTakenState) return false;
  if (At<int32_t>(team + kTeamRoles + 4 * k) != kTheRole) return false;
  const uint64_t analysis = At<uint64_t>(At<uint64_t>(record) + kAnalysisOfMatchAi);
  if (At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchInnerWidth) > std::fabs(At<float>(analysis + kAnalysisBallZ))) return false;
  const float z = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kBodyZ);
  return Sign(At<float>(analysis + kAnalysisBallZ)) == Sign(z);
}

void OnTheBallsSide(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool on = Answer(s, record, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = on;
}

}  // namespace

PES_REPLACE_ANSWERS(140529E50, OnTheBallsSide, 1)
