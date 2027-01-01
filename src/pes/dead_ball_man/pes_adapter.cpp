// 0x1409F4B30 (thinker {+4 man, +0x38 teams}) -> al, asked by 0x1409F2990. At one kind of restart: is the man his team's +0x558 names for him by
// their box and wide of the spot.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A4C930)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::dead_ball_man;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8;

bool HisManIsWide(PesState& s, uint64_t he) {
  const Numbers& n = kNumbers;
  const uint64_t clock = At<uint64_t>(At<uint64_t>(kMain) + 0x270);
  if (At<int32_t>(clock + 0x116C) == n.open_play || At<int32_t>(clock + 0x1554) != n.kind_of_restart) return false;
  const int32_t me = At<int32_t>(he + 4);
  const int side = me >= 11 && me < 22 ? 1 : 0;
  const uint32_t slot = uint32_t(me) <= 21 ? uint32_t(me) % 11 : 0;
  if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), me) + 0x5D0) != n.motion_kind) return false;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMain), side);
  if (slot >= 11) return false;
  const int32_t his = At<int32_t>(team + 0x558 + 4 * slot);
  if (uint32_t(his) > 21) return false;
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMain), his);
  const float x = At<float>(motion + 0x55C);
  const float box_line = At<float>(At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8) + 0x18);
  if (!Call<bool>(s, pes_fn_140A4C930, At<uint64_t>(he + 0x38), At<int32_t>(he + 4), x)) return false;
  if (!(box_line - n.short_of_box_m <= std::abs(At<float>(motion + 0x55C)))) return false;
  return !(n.across_from_ball_m > std::abs(At<float>(motion + 0x564) - At<float>(clock + 0x1564)));
}

void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0x38;  // a register and 0x30 bytes
  const uint64_t he = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const bool answer = HisManIsWide(s, he);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F4B30, Asked, 1, {s.gpr[RCX] + 4, 4})
