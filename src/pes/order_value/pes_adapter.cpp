// A man's value for a kind of order (0x140520E50). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A489F0) X(140A58550) X(140A489D0) X(140A3AF60) X(140A3B520) X(140A62B30) X(141B59E20) X(1408C7580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;

// (object {side +8, +0x368}, number in the team, kind, also for nobody)
void OrderValue(PesState& s) {
  using pes::order_value::kNumbers;
  const uint64_t rsp = s.gpr[RSP], self = s.gpr[RCX];
  const uint32_t number = uint32_t(s.gpr[RDX]);
  uint32_t kind = uint32_t(s.gpr[R8]);
  const bool anyway = uint8_t(s.gpr[R9]) != 0;
  uint64_t value = 0;
  if (number != 255) {
    s.gpr[RSP] = rsp - kFrame;
    const uint32_t man = uint32_t(At<int32_t>(self + 8)) * 11u + number;
    if (man <= 21 || (anyway && kind != 13)) {
      float share = 1.0f;
      if (man <= 21) {
        const uint64_t think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
        share = float(CallFromPesFrame<uint8_t>(s, pes_fn_140A58550, think)) / 100.0f;
      }
      const uint64_t orders = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), At<int32_t>(self + 8));
      const uint64_t his = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF60, orders, number);
      if (CallFromPesFrame<bool>(s, pes_fn_140A3B520, his)) {
        if (kind == 13) kind = CallFromPesFrame<uint32_t>(s, pes_fn_140A62B30, At<uint64_t>(self + 0x368), man);
        const uint64_t table = CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, his);
        const uint16_t base = CallFromPesFrame<uint16_t>(s, pes_fn_1408C7580, table, kind);
        share = share * kNumbers.gift_share + kNumbers.least_share;
        value = uint64_t(int64_t(float(base) * share));
      }
    }
    s.gpr[RSP] = rsp;
  }
  s.gpr[RAX] = value;
}

}  // namespace

PES_REPLACE_ANSWERS(140520E50, OrderValue, 1)
