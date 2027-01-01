// 0x140A63020 (rcx the match's AI, edx a side) -> the side's man of the ball: the one at +0x2601C of the analysis if he is of the side,
// else the one at +0x2483C if he is, else the side's own note (+0x78); nobody is 0xFF. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisCarrier = 0x2601C /* OPEN: how it differs from the next */, kAnalysisLastMan = 0x2483C,
                   kTeamBallMan = 0x78;
constexpr uint32_t kNobody = 0xFF;
constexpr uint64_t kStack = 0x28;

bool IsOfSide(uint32_t player, int32_t side) { return player < kPlayers && int32_t(player >= uint32_t(kTeamSize)) == side; }

uint32_t BallManOf(PesState& s, uint64_t matchAi, int32_t side) {
  const uint64_t analysis = At<uint64_t>(matchAi + kAnalysisOfMatchAi);
  const uint32_t carrier = At<uint32_t>(analysis + kAnalysisCarrier);
  if (IsOfSide(carrier, side)) return carrier;
  const uint32_t last = At<uint32_t>(analysis + kAnalysisLastMan);
  if (IsOfSide(last, side)) return last;
  const uint64_t team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint32_t noted = At<uint32_t>(team + kTeamBallMan);
  return noted < kPlayers ? noted : kNobody;
}

void SideBallMan(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = BallManOf(s, matchAi, side);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A63020, SideBallMan, 4)
