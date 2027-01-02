// 0x140523910 (the member-change object): the first of the eleven on the pitch whose condition record says something is wrong with him (+0x14,
// INF: an injury) is replaced, if 0x140521930 finds a man for him. Asked by 0x140521090.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140521000) X(140A3AF60) X(140A3B520) X(140A73E20) X(140521930) X(14051F5F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::forced_change;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8, kSide = 8, kBench = 0x368;

void Replace(PesState& s, uint64_t self) {
  const Numbers& n = kNumbers;
  const uint64_t main = At<uint64_t>(kMain);
  const int32_t side = At<int32_t>(self + kSide);
  const uint64_t clock = At<uint64_t>(main + 0x270);
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, main, side);
  if (!CallFromPesFrame<bool>(s, pes_fn_140521000, self)) return;
  for (int k = 0; k < 11; ++k) {
    const uint64_t one = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF60, team, k);
    if (!CallFromPesFrame<bool>(s, pes_fn_140A3B520, one)) continue;
    const int32_t wrong = At<int32_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A73E20, one) + 0x14);
    const int32_t man = At<int32_t>(self + kSide) * 11 + k;
    if (uint32_t(man) > 21 || At<uint8_t>(clock + man + 0x1748) == 0 || wrong == 0) continue;
    const int32_t in = CallFromPesFrame<int32_t>(s, pes_fn_140521930, self, k, n.reason, At<uint64_t>(self + kBench));
    if (in != n.nobody) CallFromPesFrame(s, pes_fn_14051F5F0, self, in, k, n.reason);
    return;
  }
}

void ForcedChange(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // a register and 0x20 bytes
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  Replace(s, self);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140523910, ForcedChange, {s.gpr[RCX] + kSide, 4})
