// 0x140A61F40 (edx the man) -> how well his record suits the place the team's table at +0x8E08 has for him: 0x1408C7550 of his record, a side's
// number and the place (1..12, else 0). rcx is not read. UNPROVEN: not built, not compared.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A3AF60) X(141B59E20) X(140A48A30) X(1408C51B0) X(1421B7D40) X(1408C7550)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;

enum { RAX = 0, RDX = 2, RSP = 4 };
constexpr uint64_t kTeamHasTheBall = 0x255, kTeamPlaces = 0x8E08;
constexpr int32_t kLastPlace = 12;
constexpr uint64_t kStack = 0x28;

uint8_t Fit(PesState& s, int32_t player) {
  const uint32_t man = uint32_t(player) < kPlayers ? uint32_t(player) % kTeamSize : 0;
  const int side = player >= kTeamSize && player < int32_t(kPlayers);
  const uint64_t object = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const uint64_t entry = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF60, object, man);
  const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, entry);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const int which = At<uint8_t>(team + kTeamHasTheBall) ? 1 : 2;
  const int32_t place = CallFromPesFrame<int32_t>(s, pes_fn_1408C51B0, team + kTeamPlaces, man, which, 3);
  const int32_t known = uint32_t(place) <= uint32_t(kLastPlace) ? place : 0;
  if (player >= int32_t(kPlayers)) return 0;
  const int again = player >= kTeamSize;
  const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), again) + kTeamPlaces;
  const uint32_t number = CallFromPesFrame<uint32_t>(s, pes_fn_1421B7D40, table);
  return CallFromPesFrame<uint8_t>(s, pes_fn_1408C7550, record, number, known);
}

void ManFit(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const int32_t player = int32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = Fit(s, player);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A61F40, ManFit, 1)
