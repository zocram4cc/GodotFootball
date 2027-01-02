// The way a man is turned (0x140697050, asked by 0x140697560). UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A48A10) X(140A4DB20) X(140A92D40) X(140A621D0) X(140A62690) X(140470D60) X(140A627E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr int kPlayers = 22, kTeamSize = 11, kEntries = 24;
constexpr uint64_t kEntryBytes = 116;

uint64_t Address(const void* it) { return reinterpret_cast<uint64_t>(it); }

// (out, teams, man, holder, from, mode): `out` is the turn in degrees
void Face(PesState& s, uint64_t out, uint64_t teams, int32_t man, int32_t holder, uint64_t from, int32_t mode) {
  namespace rules = pes::run_facing;
  const rules::Numbers n;
  const auto main = [] { return At<uint64_t>(kMain); };
  const auto team_of = [](int32_t m) -> uint32_t { return m >= kTeamSize && m < kPlayers ? 1 : 0; };
  const uint32_t team = team_of(man);
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, main(), team);
  const uint64_t pitch = At<uint64_t>(main() + 0x2AA8);
  const uint8_t way = At<uint8_t>(record + 0x254);
  const uint64_t entries = At<uint64_t>(main() + 0x180);
  float attack[4];
  pes::CallFromPesFrame(s, pes_fn_140A4DB20, Address(attack), way);

  bool turned = true;
  if (uint32_t(man) < kPlayers) {
    bool out_of_it = false;
    for (int k = 0; k < kEntries; ++k)
      if (At<int32_t>(entries + k * kEntryBytes + 0x20) == man) {
        out_of_it = At<uint8_t>(entries + k * kEntryBytes + 0xD) == 0;
        break;
      }
    if (out_of_it || At<int32_t>(record + uint64_t(man % kTeamSize) * 4 + 0xA2A0) == n.skip_order) turned = false;
  } else if (At<int32_t>(record + 0xA2A0) == n.skip_order) {
    turned = false;
  }

  // Unless a mode says otherwise: from `from` towards his own goal line's middle, against straight back
  const float forward = float(int8_t(way));
  const float goal_x = -(forward * At<float>(pitch));
  const float from_x = At<float>(from), from_z = At<float>(from + 8);
  float angle = 0.0f;
  if (!(0.0f == from_z && goal_x == from_x)) {
    angle = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, goal_x - from_x, 0.0f - from_z);
    if (0.0f > angle) angle += n.full_rad;
    angle *= n.degrees;
  }
  const float heading = At<float>(record + 0x250);
  const float back = rules::Wrapped(heading + n.half_deg, n.full_deg);
  angle = rules::Wrapped((angle - back) * n.weight / n.weight + back, n.full_deg);

  if (At<uint8_t>(record + 0xB70C) != 0) {  // OPEN: what this byte of the team is
    const float side = 0.0f > At<float>(At<uint64_t>(teams + 0x18) + 0x24834) ? -1.0f : 1.0f;
    const float sign = 0.0f > forward * side ? 1.0f : -1.0f;
    At<float>(out) = rules::Wrapped(heading - sign * n.forced_turn_deg, n.full_deg);
    return;
  }

  if (mode == 2) {
    angle = attack[0];
  } else if (mode >= 0 && mode <= 1 && turned) {
    const float side = pes::CallFromPesFrame<float>(s, pes_fn_140A621D0, mode);
    if (uint32_t(holder) < kPlayers) {
      const uint64_t match = At<uint64_t>(teams + 0x18);
      const uint32_t mine = team_of(man);
      const uint64_t list = match + 0x22E4C + int64_t(holder) * 200;  // a list for each holder: man and value
      bool level = false;
      for (int k = 0; k < kTeamSize; ++k) {
        const uint64_t entry = list + uint64_t(mine * kTeamSize + k) * 8;
        const uint32_t mate = At<uint32_t>(entry);
        if (mate >= kPlayers) break;
        if (mate == uint32_t(man)) continue;
        if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams, mine) == mate) continue;
        if (At<float>(entry + 4) >= n.list_limit) break;
        const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), mate);
        if (std::fabs(At<float>(match + 0x24834) - At<float>(body + 0x564)) > n.mate_across_m) continue;
        if (!(forward * At<float>(match + 0x2482C) > forward * At<float>(body + 0x55C))) {
          level = true;
          break;
        }
      }
      float share;
      if (level) {
        const float ball = forward * At<float>(match + 0x2482C);
        const float line = forward * At<float>(match + uint64_t(team) * 20 + 0x40);
        share = rules::Ramp(ball - line, n.past_line_from_m, n.past_line_to_m);
      } else {
        const float ball = forward * At<float>(match + 0x2482C), half = At<float>(pitch);
        share = rules::Ramp(ball, half * n.ball_from_share, half * n.ball_to_share);
      }
      const float add = (share * n.weight * n.turn_more_deg / n.weight + n.turn_deg) * side;
      float turn[2];
      const uint64_t result = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140470D60, Address(attack), Address(turn), add);
      angle = At<float>(result);
    }
  }
  pes::CallFromPesFrame(s, pes_fn_140A627E0, teams, 0);  // its answer is not used
  At<float>(out) = angle;
}

void RunFacing(PesState& s) {
  constexpr uint64_t kBelow = 0xE8;  // seven registers and 0xB0 bytes
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX];
  const int32_t man = int32_t(s.gpr[R8]), holder = int32_t(s.gpr[R9]);
  const uint64_t from = s.rd(s.gpr[RSP] + 0x28, 8);
  const int32_t mode = int32_t(s.rd(s.gpr[RSP] + 0x30, 4));
  s.gpr[RSP] -= kBelow;
  Face(s, out, teams, man, holder, from, mode);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;  // 0x140697560 reads the turn through it
}

}  // namespace

PES_REPLACE_ANSWERS(140697050, RunFacing, 8, {s.gpr[RCX], 4})
