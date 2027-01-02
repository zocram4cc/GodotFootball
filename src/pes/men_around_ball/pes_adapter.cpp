// Between PES's match and around.hpp: 0x140A4F230(match ai, count, mask): adds to the count and the mask, which the caller has cleared.
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "around.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48A30) X(140A714E0) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::men_around_ball;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kContextAnalysis = 0x18, kAnalysisNextMan = 0x2483C, kAnalysisBallUp = 0x2482C, kAnalysisBallAcross = 0x24834;
constexpr uint64_t kTeamDirection = 0x254, kTeamAttacks = 0x255;  // the second INF
constexpr uint64_t kBodyUp = 0x55C, kBodyAcross = 0x564;

void Find(PesState& s, uint64_t context, uint64_t count, uint64_t mask) {
  const uint64_t analysis = At<uint64_t>(context + kContextAnalysis);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, context, 0);
  if (carrier > 21) carrier = At<uint32_t>(At<uint64_t>(context + kContextAnalysis) + kAnalysisNextMan);
  const uint8_t first_attacks = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), 0) + kTeamAttacks);
  const int attackers = first_attacks == 0 ? 1 : 0;
  const uint8_t direction = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), attackers) + kTeamDirection);
  const float sign = float(int8_t(direction));

  float defender = 0;
  const uint64_t defenders = first_attacks != 0 ? 1 : 0;
  for (uint32_t i = 0; i < 11; ++i) {
    const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, analysis, direction);
    const uint32_t player = At<uint32_t>(lists + (defenders * 11 + i) * 8);
    if (player > 21) continue;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    if (!GivesTheLine(At<float>(body + kBodyUp), At<float>(analysis + kAnalysisBallUp), sign)) continue;
    defender = At<float>(body + kBodyUp);
    break;
  }
  const float line = Line(defender, At<float>(analysis + kAnalysisBallUp), sign);

  for (int i = 0; i < 11; ++i) {
    const int player = attackers * 11 + i;
    if (uint32_t(player) > 21 || At<uint8_t>(match + kMatchOnThePitch + player) == 0 || int64_t(int32_t(carrier)) == player) continue;
    const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    if (!Counts(At<float>(body + kBodyUp), At<float>(body + kBodyAcross), At<float>(analysis + kAnalysisBallUp),
                At<float>(analysis + kAnalysisBallAcross), line, sign))
      continue;
    ++At<uint8_t>(count);
    At<uint32_t>(mask) |= 1u << i;
  }
}

void FindsThem(PesState& s) {
  const uint64_t context = s.gpr[RCX], count = s.gpr[RDX], mask = s.gpr[R8];
  s.gpr[RSP] -= 0xD8;  // PES's stack at its calls
  Find(s, context, count, mask);
  s.gpr[RSP] += 0xD8;
}

}  // namespace

PES_REPLACE(140A4F230, FindsThem, {s.gpr[RDX], 1}, {s.gpr[R8], 4})
