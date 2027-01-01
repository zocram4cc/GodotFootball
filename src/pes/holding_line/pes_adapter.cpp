// The x a team holds (0x140A513A0, asked by 0x140A510F0): 7.8 m ahead of its line, or the middle of its marked men if that is further. UNPROVEN.
#include <bit>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

using pes::At;

enum Register { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr int kPlayers = 22, kTeamSize = 11;

float Held(PesState& s, uint64_t teams, int32_t team) {
  const pes::holding_line::Numbers n;
  const uint64_t state = At<uint64_t>(At<uint64_t>(kMain) + 0x270);
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMain), team);
  float low = n.lowest_start, high = n.highest_start;
  for (int k = 0; k < kTeamSize; ++k) {
    const int32_t m = team * kTeamSize + k;
    if (uint32_t(m) >= kPlayers || At<uint8_t>(state + int64_t(team) * kTeamSize + k + 0x1748) == 0) continue;
    if (At<int32_t>(record + 0x87D0 + k * 8) != n.counted) continue;
    const float x = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), m) + 0x55C);
    low = x < low ? x : low;
    high = x > high ? x : high;
  }
  const float way = float(At<int8_t>(record + 0x254));
  const float middle = (low - high) * n.half / n.whole + high;
  const float ahead = way * n.ahead_of_line_m + At<float>(At<uint64_t>(teams + 0x18) + int64_t(team) * 20 + 0x40);
  return way * middle > (way * 0.0f + ahead) * way ? middle : ahead;
}

// (teams, team) -> x
void HoldingLine(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // five registers and 0x50 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t team = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const float x = Held(s, teams, team);
  s.gpr[RSP] += kBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(x);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140A513A0, HoldingLine)
