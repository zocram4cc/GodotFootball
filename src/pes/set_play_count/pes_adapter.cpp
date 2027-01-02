// 0x140923DB0: (-, man, event byte, tally). A tally of restarts by kind: on an event of kind 12, 13 or 14 during a restart, for a taker other
// than `man`, unless 0x140479470 holds of him or 0x140A6E320 of his setup byte.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140479470) X(140A6E320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::Main;

enum Register { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x28;
constexpr uint64_t kMainMatch = 0x270, kMen = 0x180, kMatchPlay = 0x116C, kMatchRestart = 0x1554, kTaker = 0x173C, kSetupByte = 0x1;
constexpr int32_t kRestarting = 3;
constexpr uint64_t kTallyOfRestart[] = {0x598, 0x5B8, 0x58C, 0x53C};  // restarts 2 to 5

void Count(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint8_t event = At<uint8_t>(s.gpr[R8]);
  const uint64_t tally = s.gpr[R9];
  if (event >= 248) return;
  const int kind = event & 127;
  if (kind < 12 || kind > 14) return;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kMatchPlay) != kRestarting) return;
  const uint32_t taker = At<uint32_t>(match + kTaker);
  if (taker > 21 || taker == man) return;
  s.gpr[RSP] -= kBelow;
  const int8_t setup = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), taker) + kSetupByte);
  if (!CallFromPesFrame<bool>(s, pes_fn_140479470, At<uint64_t>(Main() + kMen), taker) &&
      !CallFromPesFrame<bool>(s, pes_fn_140A6E320, int64_t(setup))) {
    const uint32_t restart = uint32_t(At<int32_t>(match + kMatchRestart)) - 2;
    if (restart < 4) ++At<uint32_t>(tally + kTallyOfRestart[restart]);
  }
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140923DB0, Count, {s.gpr[R9] + 0x53C, 0x80})
