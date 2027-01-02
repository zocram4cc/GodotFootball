// 0x140923C30: counts what a man does for tallies that are switched on (a challenge or training counter; no decision of a player).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A48910(PesState& s);

namespace {

constexpr uint64_t kBodyState = 0x5D0, kBodyState2 = 0x5D4, kWatchFirst = 0x2B78, kWatchActions = 0x2B79;
constexpr uint64_t kCountFirst = 0xFE8, kCountSeven = 0xFEC, kCountEightToTen = 0xFF0;
constexpr int kOfThis = 5;
constexpr uint64_t kEntryBelow = 0x28;  // one register and 0x20 bytes

// (., man, switches, counts)
void Tally(PesState& s) {
  using pes::At;
  using pes::carrier::Main;
  enum Register { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const uint64_t watched = s.gpr[R8], counts = s.gpr[R9];
  s.gpr[RSP] -= kEntryBelow;
  const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  if (At<int32_t>(body + kBodyState) == kOfThis && At<uint8_t>(watched + kWatchFirst) != 0) ++At<uint32_t>(counts + kCountFirst);
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), man);
  s.gpr[RSP] += kEntryBelow;
  if ((At<uint8_t>(record + 8) & 1) == 0) return;
  const int action = At<int8_t>(record + 1);
  uint64_t count = 0;
  if (action == 7 || action == 18)
    count = kCountSeven;
  else if (action >= 8 && action <= 10)
    count = kCountEightToTen;
  else
    return;
  if (At<int32_t>(body + kBodyState2) == kOfThis && At<uint8_t>(watched + kWatchActions) != 0) ++At<uint32_t>(counts + count);
}

}  // namespace

PES_REPLACE(140923C30, Tally, {s.gpr[9] + kCountFirst, 12})
