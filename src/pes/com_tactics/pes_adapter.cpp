// Between PES's match and rules.hpp: 0x1406006D0 (the evaluator of one team), run from the member-change object (0x140521090).
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A55D40) X(140A55CF0) X(140FC7ED0) X(140A60340) X(140A48A30) X(1408C5360) X(1408C58E0) X(1408C5370) X(1408C51B0) X(140A6BCA0) \
  X(141E532E0) X(140A3C050) X(140521000) X(1405FDAF0) X(1405FE440) X(140600A80)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::com_tactics;
using pes::At;
using pes::Call;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8;
constexpr uint64_t kSide = 8, kChangedAt = 0x70, kOn = 0x76, kNinthOn = 0x7F, kFirstWord = 0x80, kSecondWord = 0xA8, kThirdWord = 0xD0, kTimes = 0xF8,
                   kLevel = 0x114, kAtMost = 0x2E4, kAtLeast = 0x2F8, kChoices = 0x32C, kChoice = 0x330;  // of the evaluator

uint64_t Main() { return At<uint64_t>(kMain); }

void Evaluate(PesState& s, uint64_t self) {
  const Numbers& n = kNumbers;
  const uint64_t clock = At<uint64_t>(Main() + 0x270), time = clock + 0x1168;
  if (uint32_t(At<int32_t>(time) - n.first_state) >= uint32_t(n.states)) return;
  if (Call<bool>(s, pes_fn_140A55D40, At<uint64_t>(Main() + 0x180), At<int32_t>(self + kSide), n.paused_question)) return;
  if (Call<bool>(s, pes_fn_140A55CF0, At<uint64_t>(Main() + 0x180), At<int32_t>(self + kSide))) return;
  alignas(16) uint8_t setting[32] = {};
  Call(s, pes_fn_140FC7ED0, At<uint64_t>(Main() + 0x220), AddressOf(setting));
  if (Call<int32_t>(s, pes_fn_140A60340, AddressOf(setting)) < n.least_setting) return;

  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), At<int32_t>(self + kSide));
  const uint64_t plans = team + 0x8E08;
  if (Call<bool>(s, pes_fn_1408C5360, plans)) return;
  for (int k = 0; k < n.plans; ++k)
    if (Call<bool>(s, pes_fn_1408C58E0, plans, k) && Call<bool>(s, pes_fn_1408C5370, plans, k)) return;
  for (int k = 0; k < 11; ++k) {
    const int32_t man = At<int32_t>(self + kSide) * 11 + k;
    if (uint32_t(man) > 21 || At<uint8_t>(clock + man + 0x1748) == 0) continue;
    const int32_t first = Call<int32_t>(s, pes_fn_1408C51B0, plans, k, 1, 0);
    if (Call<int32_t>(s, pes_fn_1408C51B0, plans, k, 1, 1) != first) return;
    if (Call<int32_t>(s, pes_fn_1408C51B0, plans, k, 1, 2) != first) return;
  }

  // Not again before the wait is over.
  const float minutes = Call<float>(s, pes_fn_140A6BCA0, At<uint64_t>(Main() + 0x2C0));
  const float rate = float(Call<uint32_t>(s, pes_fn_141E532E0));
  const uint32_t wait = uint32_t(int64_t(rate * minutes * n.wait_scale));
  if (float(wait) > Call<float>(s, pes_fn_140A3C050, time) - At<float>(self + kChangedAt)) return;

  const bool flag = Call<bool>(s, pes_fn_140521000, self);
  Call(s, pes_fn_1405FDAF0, self);
  Call(s, pes_fn_1405FE440, self);
  int32_t first = 255, second = 255, third = 255;
  int32_t chosen = 0;
  for (uint8_t i = 0; i < At<uint32_t>(self + kChoices); ++i) {
    const int32_t choice = At<int32_t>(self + kChoice + 4 * i);
    if (choice == 0 || choice >= 10) break;
    if (!Call<bool>(s, pes_fn_140600A80, self, choice, uint8_t(flag), AddressOf(first), AddressOf(second), AddressOf(third))) continue;
    chosen = choice;
    At<float>(self + kChangedAt) = Call<float>(s, pes_fn_140A3C050, time);
    const int32_t word = At<int32_t>(team + 0x134);
    const int level = LevelAfter(choice, word, -1);
    if (level >= 0) At<int32_t>(self + kLevel) = level;
    break;
  }

  if (WantsTheNinth(At<float>(self + kAtLeast), At<float>(self + kAtMost))) {
    At<float>(self + kChangedAt) = Call<float>(s, pes_fn_140A3C050, time);
    At<uint8_t>(self + kNinthOn) = 1;
    if (chosen == 0) chosen = n.last_choice;
  } else {
    At<uint8_t>(self + kNinthOn) = 0;
  }
  if (chosen == 0) return;
  At<uint8_t>(self + kOn + chosen) = 1;
  At<int32_t>(self + kFirstWord + 4 * int64_t(chosen)) = first;
  At<int32_t>(self + kSecondWord + 4 * int64_t(chosen)) = second;
  At<int32_t>(self + kThirdWord + 4 * int64_t(chosen)) = third;
  ++At<uint8_t>(self + kTimes + chosen);
}

void TacticalChange(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // three registers and 0x70 bytes
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  Evaluate(s, self);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(1406006D0, TacticalChange, {s.gpr[RCX] + kChangedAt, kLevel + 4 - kChangedAt})
