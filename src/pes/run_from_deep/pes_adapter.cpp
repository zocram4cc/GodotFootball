// May this man start a run from behind (0x1405AA480, asked by 0x14059BA60). It only answers. UNPROVEN.
#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(1405969B0) X(140A714E0) X(1405A4830) X(140A4F230) X(140A4C720) X(140A4C9A0) X(1405975C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr int kPlayers = 22, kTeamSize = 11;

bool May(PesState& s, uint64_t teams, int32_t man) {
  const pes::run_from_deep::Numbers n;
  const auto main = [] { return At<uint64_t>(kMain); };
  const uint32_t team = man >= kTeamSize && man < kPlayers ? 1 : 0;
  const auto team_record = [&] { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), team); };
  if (At<int32_t>(team_record() + 0xA508) != 2) return false;
  const uint64_t match = At<uint64_t>(teams + 0x18);
  const int32_t holder = pes::CallFromPesFrame<int32_t>(s, pes_fn_1405969B0, teams, team);
  if (uint32_t(holder) >= kPlayers) return false;
  const bool listed = uint32_t(man) < kPlayers;
  // OPEN: a byte for each holder and man; set, he stays
  if (listed && At<uint8_t>(match + int64_t(holder) * 200 + 0x22EFE + man) != 0) return false;
  const int slot = listed ? man % kTeamSize : 0;
  if (At<int32_t>(team_record() + 0x4C00 + slot * 4) <= 3) return false;  // only the kinds above 3
  const uint8_t way = At<uint8_t>(team_record() + 0x254);
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, match, way);
  if (listed && At<uint8_t>(record + man + 0xB2) > 2) return false;
  if (pes::CallFromPesFrame<bool>(s, pes_fn_1405A4830, teams, man, 0, uint8_t(1))) return false;

  uint8_t count = 0;
  int32_t other = 0;
  pes::CallFromPesFrame(s, pes_fn_140A4F230, teams, reinterpret_cast<uint64_t>(&count), reinterpret_cast<uint64_t>(&other));
  if (count > 1) return false;

  const uint64_t he = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
  const uint64_t him = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), holder);
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A4C720, At<float>(him + 0x55C), At<float>(he + 0x55C), way, n.ahead_of_holder_m)) return false;
  const float half_length = At<float>(At<uint64_t>(main() + 0x2AA8) + 0x18);
  const float forward = float(int8_t(way));
  if (forward * At<float>(he + 0x55C) > half_length * n.he_deepest_share) return false;
  if (forward * At<float>(him + 0x55C) > half_length * n.holder_share) return false;
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, teams, man, n.last_argument_m)) return false;
  return pes::CallFromPesFrame<uint8_t>(s, pes_fn_1405975C0, teams, team, 0, uint8_t(1)) <= 2;
}

// (teams, man) -> whether he may
void MayRunFromDeep(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // three registers and 0x30 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool may = May(s, teams, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AA480, MayRunFromDeep, 1)
