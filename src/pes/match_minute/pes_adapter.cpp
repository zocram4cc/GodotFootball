// Between PES's match and minute.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "minute.hpp"

#define PES_FUNCTIONS(X) X(140A3C050) X(140A6BD60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

enum Register { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kClock = 0x1168;  // in the match: the period first, the time 0x140A3C050 reads behind it

// (match) -> minute
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 0x20 bytes
  const uint64_t clock = s.gpr[RCX] + kClock;
  s.gpr[RSP] -= kBelow;
  const float seconds = pes::CallFromPesFrame<float>(s, pes_fn_140A3C050, clock);
  const uint32_t played = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A6BD60, seconds);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = pes::match_minute::Minute(pes::At<int32_t>(clock), played, pes::match_minute::Numbers{});
}

}  // namespace

PES_REPLACE_ANSWERS(140A74DB0, Ask, 4)
