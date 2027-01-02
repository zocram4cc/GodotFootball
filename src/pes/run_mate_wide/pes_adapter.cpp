// Is a mate with order 30 out wide where this man is going (0x1405AB990, asked by 0x14059BA60); his bit goes into the mask. UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A48910) X(140A489F0) X(140A580A0) X(1405A7FE0) X(140A401C0) X(141E532D0) X(140596C30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr int kPlayers = 22, kTeamSize = 11;

bool Wide(PesState& s, uint64_t teams, int32_t man, float length, uint64_t point, uint64_t mask) {
  const pes::run_mate_wide::Numbers n;
  if (n.least_m > length) return false;
  const auto main = [] { return At<uint64_t>(kMain); };
  const uint32_t team = man >= kTeamSize && man < kPlayers ? 1 : 0;
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), team);
  const uint64_t state = At<uint64_t>(main() + 0x270);
  const uint64_t he = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
  const uint64_t pitch = At<uint64_t>(main() + 0x2AA8);
  const float box = At<float>(pitch + 0x1C);  // OPEN: a width across; he is inside it, the mate beyond it
  if (std::fabs(At<float>(he + 0x564)) > box) return false;
  if (std::fabs(At<float>(point + 8)) > At<float>(pitch + 0x14)) return false;
  const int32_t now = At<int32_t>(At<uint64_t>(main() + 0x270) + 0x1198);

  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t mate = team * kTeamSize + k;
    if (mate >= kPlayers || At<uint8_t>(state + mate + 0x1748) == 0 || mate == uint32_t(man)) continue;
    if (At<int32_t>(record + 0xA2A0 + k * 4) != n.order) continue;
    const uint64_t latest = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A401C0, record + k * 52 + 0xA2CC, 0);
    const int32_t duration = At<int32_t>(latest + 8), begun = At<int32_t>(latest + 4);
    float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    const int32_t since = int32_t(uint32_t(begun) - uint32_t(duration) + uint32_t(now));
    if (int32_t(std::fabs(float(since))) < int32_t(int64_t(fps * n.order_seconds + 0.5f))) continue;
    const uint64_t motion = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main(), mate);
    if ((At<uint8_t>(motion + 8) >> 3) & 1) continue;
    const uint64_t last = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main(), mate);
    const int32_t ago = int32_t(uint32_t(now) - At<uint32_t>(last + 0x14A8));
    const int32_t ago_abs = int32_t(std::fabs(float(ago)));
    fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    if (ago_abs < int32_t(int64_t(fps * n.last_seconds + 0.5f))) continue;
    const uint64_t his = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main(), mate);
    if (pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A580A0, his) == n.position_ends) return false;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_1405A7FE0, teams, mate, uint8_t(1))) continue;
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), mate);
    if (box > std::fabs(At<float>(body + 0x564))) continue;
    float going[4];
    pes::CallFromPesFrame(s, pes_fn_140596C30, reinterpret_cast<uint64_t>(going), teams, man);
    if (box > std::fabs(going[2])) continue;
    At<uint32_t>(mask) |= 1u << (k & 31);
    return true;
  }
  return false;
}

// (teams, man, length, point, mask) -> whether there is one
void MateWide(PesState& s) {
  constexpr uint64_t kBelow = 0xB8;  // five registers and 0x90 bytes
  const uint64_t teams = s.gpr[RCX], point = s.gpr[R9], mask = s.rd(s.gpr[RSP] + 0x28, 8);
  const int32_t man = int32_t(s.gpr[RDX]);
  const float length = s.x_f32(2);
  s.gpr[RSP] -= kBelow;
  const bool wide = Wide(s, teams, man, length, point, mask);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = wide;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AB990, MateWide, 1, {s.rd(s.gpr[RSP] + 0x28, 8), 4})
