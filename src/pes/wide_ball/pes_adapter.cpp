// Between PES's match and rules.hpp: 0x140644B80 (the teams, a man) -> al.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(1405A5FF0) X(140A48A30) X(140A48A10) X(1405969B0) X(140A4E720) X(140507740)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::wide_ball;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8, kBallAcross = 0x24834, kMenTables = 0x22E4C, kMenBytes = 200;

uint64_t Main() { return At<uint64_t>(kMain); }

bool Answer(PesState& s, uint64_t teams, int32_t man) {
  const Numbers& n = kNumbers;
  if (!Call<bool>(s, pes_fn_1405A5FF0, teams, man)) return false;
  const int side = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float direction = float(At<int8_t>(team + 0x254));
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const float box_line = At<float>(At<uint64_t>(Main() + 0x2AA8) + 0x18);
  if (!NearTheirBox(box_line, direction * At<float>(motion + 0x55C))) return false;
  const int32_t holder = Call<int32_t>(s, pes_fn_1405969B0, teams, side);
  if (uint32_t(holder) > 21) return false;
  const float ball_across = std::abs(At<float>(At<uint64_t>(teams + 0x18) + kBallAcross));
  const uint64_t field = At<uint64_t>(Main() + 0x2AA8);
  if (!BallIsWide(At<float>(field + 0x1C), ball_across)) return false;

  // Mates in the middle: one in the box ends the count.
  const float box_half_width = At<float>(field + 0x14);
  uint8_t in_middle = 0;
  for (int k = 0; k < 11; ++k) {
    const int mate = 11 * side + k;
    if (mate == holder || mate == man || uint32_t(mate) > 21 || At<uint8_t>(At<uint64_t>(Main() + 0x270) + mate + 0x1748) == 0) continue;
    const uint64_t place = Call<uint64_t>(s, pes_fn_140A48A10, Main(), mate) + 0x55C;
    if (direction * At<float>(place) > box_line && box_half_width > std::abs(At<float>(place + 8))) {
      ++in_middle;
      break;
    }
    if (At<int32_t>(team + 0xA2A0 + 4 * k) == n.waiting_task) ++in_middle;
  }
  if (in_middle > n.most_in_middle) return false;

  const uint64_t block = At<uint64_t>(teams + 0x18);
  const uint64_t to_holder = kMenTables + kMenBytes * int64_t(holder);
  if (uint32_t(man) <= 21 && At<uint8_t>(block + to_holder + 0xB2 + man) > n.near_rank) return true;
  const float facing = At<float>(team + 0x250);
  if (!Call<bool>(s, pes_fn_140A4E720, teams, holder, facing, n.wide_deg, n.wide_m, uint8_t(0), uint8_t(1), 0.f)) return true;
  if (!Call<bool>(s, pes_fn_140A4E720, teams, holder, facing, n.narrow_deg, n.narrow_m, uint8_t(0), uint8_t(1), 0.f)) return true;

  const uint64_t mates = Call<uint64_t>(s, pes_fn_140507740, block, holder);
  for (int k = 0; k < 11; ++k) {
    const int32_t mate = At<int32_t>(mates + 8 * (11 * side + k));
    if (uint32_t(mate) > 21 || mate == holder || mate == man) continue;
    return !(At<float>(block + to_holder + 8 * (11 * side + k) + 4) > n.third_mate_squared);
  }
  return false;
}

// (teams, man) -> al
void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0xC8;  // two registers and 0xB8 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool answer = Answer(s, teams, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140644B80, Asked, 1, {s.gpr[RSP], 8})
