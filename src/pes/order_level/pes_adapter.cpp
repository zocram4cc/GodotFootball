// 0x140A4F520: the step (1, 2, 3 ...) a team plays an order at: from the level its record holds (+0xB8A4, 0..) and a table of the
// caller, one column for each order id. What the ids are is OPEN.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A63950) X(140A50250) X(140A627E0) X(140A63680)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;

constexpr uint64_t kTeamLevel = 0xB8A4, kTeamFlag = 0xB6EA, kTeamMan = 0x78, kTeamsAnalysis = 0x18, kAnalysisNextMan = 0x2483C;
constexpr uint64_t kEntryBelow = 0x48;  // five registers and 0x20 bytes
constexpr int kOwnWay = 39;             // judged apart from the others

uint8_t Step(PesState& s, uint64_t teams, uint64_t table, uint32_t side, int order, bool raised) {
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  uint8_t level = At<uint8_t>(record + kTeamLevel);
  const auto ordered = [&](int what) { return CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, side, what, 255); };
  if (order == kOwnWay) {
    if (level == 0) return 0;
    if (!ordered(4) && CallFromPesFrame<int32_t>(s, pes_fn_140A50250, teams, side, 1) < 2) return 1;
    return uint8_t((level > 1 ? 1 : 0) + 1);
  }
  if (ordered(6)) {
    if (order == 29 || order == 47) return 0;
    if (order == 30) return 1;
  }
  bool bump = false;
  if (order == 30) {
    uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
    if (who > 21) {
      who = At<uint32_t>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisNextMan);
      if (who > 21) who = At<uint32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamMan);
    }
    bump = CallFromPesFrame<bool>(s, pes_fn_140A63680, teams, who);
  }
  if (level < 4 && (raised || bump)) ++level;
  // The caller's table: which of its columns each order reads.
  switch (order) {
    case 29: return At<uint8_t>(table + 4 * level + 0x6C);
    case 30: return At<uint8_t>(table + 4 * level + 0x44);
    case 31: {
      const uint8_t step = At<uint8_t>(table + 4 * level + 0x58);
      return At<uint8_t>(record + kTeamFlag) != 0 ? 5 : step;
    }
    case 32: return At<uint8_t>(table + 4 * level + 0x1C);
    case 33: return At<uint8_t>(table + 4 * level + 0x08);
    case 47: return At<uint8_t>(table + 4 * level + 0x30);
    default: return 1;
  }
}

// (teams, table, side, order, raised) -> step
void AskStep(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint64_t teams = s.gpr[RCX], table = s.gpr[RDX];
  const uint32_t side = uint32_t(s.gpr[R8]);
  const int order = int32_t(s.gpr[R9]);
  const bool raised = At<uint8_t>(s.gpr[RSP] + 0x28) != 0;
  s.gpr[RSP] -= kEntryBelow;
  const uint8_t step = Step(s, teams, table, side, order, raised);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = step;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4F520, AskStep, 1)
