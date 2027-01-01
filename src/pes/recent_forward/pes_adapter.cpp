// Between PES's match and rules.hpp: 0x140632320, asked by 0x140632AE0.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A3E7D0) X(140A63830) X(140A3E190) X(141E532E0) X(140A62EA0) X(140A48A30) X(140A4F210) X(140A48A10) X(140439E50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8 };

constexpr uint64_t kObjectTeams = 0x0, kObjectWhich = 0x10, kRecords = 0xE0, kMainTeams = 0x270, kFrame = 0x1198;
constexpr uint64_t kRecordKind = 0x0, kRecordWho = 0x4, kRecordFrame = 0x10, kTeamForward = 0x254, kBodyPlace = 0x55C;

// A record of kind 1, two seconds old at most, by a man from whom the way to `man` leads forward.
bool Answer(PesState& s, uint64_t object, uint32_t man) {
  const uint64_t teams = At<uint64_t>(object + kObjectTeams), records = At<uint64_t>(teams + kRecords);
  const auto Record = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, records, 0u); };
  uint64_t room = 0;
  const uint64_t named = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E7D0, records, AddressOf(room), 0u);
  if (CallFromPesFrame<bool>(s, pes_fn_140A63830, teams, At<uint64_t>(named))) return false;
  if (At<uint32_t>(Record() + kRecordKind) != 1) return false;
  const uint32_t now = At<uint32_t>(At<uint64_t>(Main() + kMainTeams) + kFrame);
  const uint32_t ago = now - At<uint32_t>(Record() + kRecordFrame);
  if (ago > CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) * pes::recent_forward::kNumbers.recent_s) return false;
  const uint64_t who = At<uint64_t>(Record() + kRecordWho);
  const uint32_t from = CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, At<uint64_t>(object + kObjectTeams), who);
  if (from >= uint32_t(kPlayers)) return false;

  const uint32_t which = At<uint32_t>(object + kObjectWhich);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), uint32_t(which == 0));
  float ahead[2] = {};
  CallFromPesFrame(s, pes_fn_140A4F210, AddressOf(ahead), uint32_t(At<uint8_t>(team + kTeamForward)));
  const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), from);
  const uint64_t other = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  float bearing = 0.0f;
  CallFromPesFrame(s, pes_fn_140439E50, AddressOf(bearing), his + kBodyPlace, other + kBodyPlace);
  return pes::recent_forward::Forward(bearing, ahead[0]);
}

void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // three registers and 0x20 bytes
  const uint64_t object = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  const bool yes = Answer(s, object, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140632320, Ask, 1)
