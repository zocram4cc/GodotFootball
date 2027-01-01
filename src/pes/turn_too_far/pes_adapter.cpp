// 0x14211D9C0 (out, ?, thought {+0 man, +0x10 way, +0x24}, situation {+0x6C}, player with the ball, ?, ?, intent {+0 kind, +0xC way}): the turn the
// intent asks for (out + 0xD0 and + 0xD4) and whether it is too much (out + 0xD8), by four levels of pressure records. Asked by 0x14211D710.
// The records' counts (+0x30, +0x34, +0x38, INF: men about him by distance) come from 0x14069A3E0.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(142119DF0) X(14043A020) X(141052E30) X(14069A3E0) X(140A6E300)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::turn_too_far;
using pes::At;
using pes::Call;

enum { RCX = 1, RSP = 4, R8 = 8, R9 = 9 };

void Judge(PesState& s, uint64_t out, uint64_t thought, uint64_t situation, uint64_t holder, uint64_t asked, uint64_t intent) {
  const Numbers& n = kNumbers;
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, At<uint64_t>(0x1436F3DC8), At<int32_t>(thought));
  At<uint64_t>(out + 0xD0) = 0;
  if (Call<bool>(s, pes_fn_142119DF0, intent) && At<int32_t>(intent) == n.aimed_kind) {
    At<float>(out + 0xD0) = Call<float>(s, pes_fn_14043A020, At<float>(intent + 0xC), out + 0xC0);
    At<float>(out + 0xD4) = Call<float>(s, pes_fn_14043A020, At<float>(intent + 0xC), thought + 0x10);
  }
  At<uint8_t>(out + 0xD8) = At<uint8_t>(holder + 0x31C1);

  const auto flag = [&] { At<uint8_t>(out + 0xD8) = 1; };
  const auto turns_over = [&](float degrees) {
    if (!(At<float>(out + 0xD0) <= degrees)) flag();
  };
  const auto record = [&](uint64_t count) { return At<uint32_t>(Call<uint64_t>(s, pes_fn_14069A3E0, holder + 0x2124, 255) + count); };
  const auto calm = [&] { return At<uint8_t>(situation + 0x6C) == 0; };

  const int32_t what = Call<int32_t>(s, pes_fn_141052E30, asked);
  if (what == 0) {
    turns_over(n.any_deg);
  } else if (what == n.caught_kind) {
    if (record(0x34) > 0) turns_over(calm() ? n.wide_deg : n.middle_deg);
  } else if (what == n.fourth_kind) {
    if (calm()) return;
    if (record(0x30) > 0) turns_over(n.wide_deg);
    if (record(0x30) >= 2) turns_over(n.middle_deg);
  } else {
    if (record(0x38) > 0) turns_over(n.wide_deg);
    if (record(0x34) > 0) turns_over(calm() ? n.narrow_deg : n.tight_deg);
    if (record(0x30) > 0) flag();
    if (Call<bool>(s, pes_fn_140A6E300, int(At<int8_t>(body + 1)))) flag();
    if (!(At<float>(thought + 0x24) > 0.f)) turns_over(n.tight_deg);
  }
}

void TurnTooFar(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // a register and 0x20 bytes
  const uint64_t out = s.gpr[RCX], thought = s.gpr[R8], situation = s.gpr[R9];
  const uint64_t holder = s.rd(s.gpr[RSP] + 0x28, 8), asked = s.rd(s.gpr[RSP] + 0x30, 8), intent = s.rd(s.gpr[RSP] + 0x40, 8);
  s.gpr[RSP] -= kBelow;
  Judge(s, out, thought, situation, holder, asked, intent);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(14211D9C0, TurnTooFar, {s.gpr[RCX] + 0xD0, 9})
