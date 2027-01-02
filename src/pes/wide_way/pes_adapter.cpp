// 0x14059FC10 (teams, man, from, to) -> al, asked by 0x1405976D0. Yes for a man starting wide (at least the field's +0x14 from the middle), with
// the ball wider still (at least +0x1C) and no narrower than him, whose way from `from` to `to` leaves his team's way of attack.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140439EF0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::wide_way;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMain = 0x1436F3DC8, kBallAcross = 0x24834, kSlotKind = 0x290, kSlotBytes = 64, kTeamWay = 0x250;

bool GoesWide(PesState& s, uint64_t teams, int32_t man, uint64_t from, uint64_t to) {
  const Numbers& n = kNumbers;
  const int side = man >= 11 && man < 22 ? 1 : 0;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMain), side);
  const uint64_t slot = uint32_t(man) <= 21 ? uint32_t(man) % 11 : 0;
  const int32_t kind = At<int32_t>(team + kSlotBytes * slot + kSlotKind);
  if (kind == n.barred_slot_kind || kind == n.other_barred_slot_kind) return false;
  const uint64_t block = At<uint64_t>(teams + 0x18);
  const float way = Call<float>(s, pes_fn_140439EF0, from, to);
  const float his = std::abs(At<float>(from + 8));
  const uint64_t field = At<uint64_t>(At<uint64_t>(kMain) + 0x2AA8);
  if (At<float>(field + 0x14) > his) return false;
  const float balls = std::abs(At<float>(block + kBallAcross));
  if (At<float>(field + 0x1C) > balls) return false;
  if (his > balls) return false;
  return !(n.off_the_attack_deg > std::abs(Call<float>(s, pes_fn_14043A0A0, At<float>(team + kTeamWay), way)));
}

void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // a register and 0x20 bytes
  const uint64_t teams = s.gpr[RCX], from = s.gpr[R8], to = s.gpr[R9];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool answer = GoesWide(s, teams, man, from, to);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14059FC10, Asked, 1, {s.gpr[R8], 12})
