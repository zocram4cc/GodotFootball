// 0x140A62360 (rcx the match's AI, edx a side, r8b passed on) -> a man or 0xFF: which of the side answers best to 0x140A63360, once one of the four
// entries of the analysis for the side says 3 with nobody named. The first man answering 1 is taken; else the last who answers 2.
// UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_140A63360(PesState& s);

namespace {

using pes::At;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kMainMatch = 0x270, kEntryKind = 0x25CF8, kEntryMan = 0x25D38;  // four a side; OPEN what they hold
constexpr int kEntries = 4;
constexpr uint32_t kNobody = 0xFF;
constexpr uint64_t kStack = 0x38;

bool Open(uint64_t analysis, int32_t side) {
  for (int entry = 0; entry < kEntries; ++entry) {
    const int64_t at = (int64_t(side) * kEntries + entry) * 4;
    if (At<int32_t>(analysis + at + kEntryKind) == 3 && At<uint32_t>(analysis + at + kEntryMan) == kNobody) return true;
  }
  return false;
}

uint32_t Best(PesState& s, uint64_t matchAi, int32_t side, uint8_t how) {
  if (side >= 2 || !Open(At<uint64_t>(matchAi + kAnalysisOfMatchAi), side)) return kNobody;
  uint32_t best = kNobody;
  for (int man = 0; man < kTeamSize; ++man) {
    const uint32_t player = uint32_t(side * kTeamSize + man);
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (player >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + player)) continue;
    const uint8_t answer = pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A63360, matchAi, player, how);
    if (answer == 1) return player;
    if (answer == 2) best = player;
  }
  return best;
}

void FirstToBall(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], entry = s.gpr[RSP];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint8_t how = uint8_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Best(s, matchAi, side, how);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A62360, FirstToBall, 4)
