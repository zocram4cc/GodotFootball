// PES's 0x1406FA9F0: (an object, on) -> its two parts 3 and 4 (OPEN what they are) are told to come (those at state 0 or 3) or to go (1 or 2),
// over a tenth of a second.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../translated/pes_dispatch.hpp"

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kHolder = 0xA08, kSet = 0x118, kParts = 0xB0, kState = 0x94, kSlotOn = 0x20, kSlotOff = 0x28;
constexpr float kOver_s = 0.1f;

void SwitchParts(PesState& s) {
  const uint64_t object = s.gpr[RCX];
  const bool on = uint8_t(s.gpr[RDX]) != 0;
  s.gpr[RSP] -= 0x38;
  const uint64_t set = At<uint64_t>(At<uint64_t>(object + kHolder) + kSet);
  for (const int which : {3, 4}) {
    const uint64_t part = At<uint64_t>(set + kParts + 8 * which);
    const uint32_t state = At<uint32_t>(part + kState);
    const bool asked = on ? state == 0 || state == 3 : state - 1 <= 1;
    if (!asked) continue;
    const uint64_t function = At<uint64_t>(At<uint64_t>(part) + (on ? kSlotOn : kSlotOff));
    CallFromPesFrame(s, pes_dispatch_lookup(function).fn, part, kOver_s);
  }
  s.gpr[RSP] += 0x38;
}

}  // namespace

PES_REPLACE_ORDERS(1406FA9F0, SwitchParts)
