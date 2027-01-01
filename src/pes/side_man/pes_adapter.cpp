// PES's 0x1405969B0: (the match's AI, a side) -> a man, 255 for none. In order: at the listed restart the first listed man whose position fits; the
// man with the ball if he is the side's; the analysis' man if he is; the team's man.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "side_man.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A6E320) X(140A627E0) X(140A48A30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using namespace pes::side_man;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kRulesState = 0x1554, kRulesSide = 0x1558, kRulesMen = 0x173C;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisHolder = 0x2483C, kTeamsMan = 0x78;

uint32_t Find(PesState& s, uint64_t match_ai, int side) {
  uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t rules = At<uint64_t>(main + kMainRules);
  if (At<int32_t>(rules + kRulesState) == kRestartOfTwo && At<int32_t>(rules + kRulesSide) == side) {
    for (int k = 0; k < kListed; ++k) {
      const uint32_t man = At<uint32_t>(rules + kRulesMen + 4 * k);
      if (man > 21) continue;
      const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main, man);
      if (CallFromPesFrame<bool>(s, pes_fn_140A6E320, int64_t(At<int8_t>(record + 1)))) return man;
      main = At<uint64_t>(kMatchMain);
    }
  }
  const uint32_t holder = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, match_ai, 0);
  if (IsOfSide(holder, side)) return holder;
  const uint32_t measured = At<uint32_t>(At<uint64_t>(match_ai + kAnalysisOfMatchAi) + kAnalysisHolder);
  if (IsOfSide(measured, side)) return measured;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side);
  const uint32_t teams_man = At<uint32_t>(team + kTeamsMan);
  return teams_man <= 21 ? teams_man : kNobody;
}

void SidesMan(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const int side = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x28;
  const uint32_t man = Find(s, match_ai, side);
  s.gpr[RSP] += 0x28;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(1405969B0, SidesMan, 4)
