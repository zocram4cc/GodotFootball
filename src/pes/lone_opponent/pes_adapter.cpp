// 0x14052C720 (rcx side's context, edx a man to leave out, r8d another man or none): at a restart of kind 4, is just one opponent near? The first on
// the analysis's list is within 15 m and the next farther than 19 m; 2 m more and less with the third argument a man. OPEN which place the
// distances are from. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

void pes_fn_1415A1780(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kContextSide = 0x10, kAnalysisOfMatchAi = 0x18, kList = 0x2470C, kPlaceOfMan = 0xB2, kSquared = 4, kMainMatch = 0x270,
                   kMatchState = 0x116C, kMatchRestart = 0x1554;
constexpr int32_t kRestartFour = 4;
constexpr float kNear_m = 15.0f, kNext_m = 19.0f, kWithAMan_m = 2.0f;
constexpr uint32_t kNobody = 0xFF;
constexpr uint64_t kStack = 0x38;

bool Lone(PesState& s, uint64_t context, uint32_t player, uint32_t with) {
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchState) == 1 || At<int32_t>(match + kMatchRestart) != kRestartFour || player >= kPlayers) return false;
  const int32_t side = At<int32_t>(context + kContextSide);
  const uint64_t list = At<uint64_t>(At<uint64_t>(context) + kAnalysisOfMatchAi) + kList;
  const int other = uint32_t(side) <= 1 ? side == 0 : 0;

  uint32_t first = kNobody, second = kNobody;
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = At<uint32_t>(list + 8 * uint64_t(other * kTeamSize + k));
    if (man >= kPlayers || man == player) continue;
    if (first < kPlayers) {
      second = man;
      break;
    }
    first = man;
  }
  if (first >= kPlayers || second >= kPlayers) return false;

  const auto distance = [&](uint32_t man) {
    const uint32_t from = man < uint32_t(kTeamSize) ? 0 : kTeamSize;
    const uint64_t at = At<uint8_t>(list + man + kPlaceOfMan) + from;
    return CallFromPesFrame<float>(s, pes_fn_1415A1780, At<float>(list + 8 * at + kSquared));
  };
  const float nearest = distance(first);
  const float give = with < kPlayers ? kWithAMan_m : 0.0f;
  if (!(give + kNear_m > nearest)) return false;
  return distance(second) > kNext_m - give;
}

void LoneOpponent(PesState& s) {
  const uint64_t context = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t player = uint32_t(s.gpr[RDX]), with = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Lone(s, context, player, with);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(14052C720, LoneOpponent, 1)
