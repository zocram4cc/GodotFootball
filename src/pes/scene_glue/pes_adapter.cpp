// Four of PES's glue functions at 0x14050Cxxx/0x14050Dxxx, as their adapters. What the object they work on is, is OPEN. UNPROVEN.
#include "../carrier_memory.hpp"
#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X) X(140A6A3B0) X(1405B5960) X(14050E770) X(140422C10) X(141F9C3B0) X(141863350) X(141E532E0) X(14050EEE0) X(14050B490) X(14050D610)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using pes::At;

enum Register { RCX = 1, RSP = 4 };

constexpr uint64_t kMainSceneSource = 0x310, kMatchTicksInPlay = 0x119C;

// 0x14050CC40: asks 0x14050E770 for its event 6 of kind 9 at the place 0x1405B5960 gives (OPEN).
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x58;
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const uint64_t source = At<uint64_t>(Main() + kMainSceneSource), field = At<uint64_t>(Main() + kMainField);
  alignas(16) float at[4] = {};
  const uint32_t what = source != 0 ? pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A6A3B0, source) : 0;
  pes::CallFromPesFrame(s, pes_fn_1405B5960, AddressOf(at), field);
  pes::CallFromPesFrame(s, pes_fn_14050E770, self, what, 6, 9, AddressOf(at), 0, 0xFF, 0xFF);
  s.gpr[RSP] += kBelow;
}

// 0x14050D610: two flags from a child object and the system (OPEN).
void Refresh(PesState& s) {
  constexpr uint64_t kBelow = 0x28;
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  const uint64_t child = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140422C10, self + 0x3C8);
  const bool busy = child != 0 && pes::CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, child);
  if (At<uint64_t>(self + 0x3E0) != 0) At<uint64_t>(self + 0x3E0) = 0;
  if (!busy) {
    const uint8_t ended = At<uint8_t>(self + 0x3B0) != 0 && !pes::CallFromPesFrame<bool>(s, pes_fn_141863350);
    At<uint8_t>(self + 0x3B1) = ended;
    At<uint8_t>(self + 0x3B0) = pes::CallFromPesFrame<uint8_t>(s, pes_fn_141863350);
  }
  s.gpr[RSP] += kBelow;
}

// 0x14050CCE0: refresh, then after five seconds of play one function, before that another.
void RefreshAndGo(PesState& s) {
  constexpr uint64_t kBelow = 0x28;
  const uint64_t self = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  pes::CallFromPesFrame(s, pes_fn_14050D610, self);
  const uint32_t ticks = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTicksInPlay);
  const uint32_t five = 5 * pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0);
  s.gpr[RSP] += kBelow;
  s.gpr[RCX] = self;  // both are jumped to, not called
  if (ticks > five)
    pes_fn_14050EEE0(s);
  else
    pes_fn_14050B490(s);
}

// 0x14050CD40: a jump to 0x14050D610.
void JustRefresh(PesState& s) { Refresh(s); }

}  // namespace

PES_REPLACE(14050CC40, Ask, )
PES_REPLACE(14050D610, Refresh, {s.gpr[RCX] + 0x3B0, 2}, {s.gpr[RCX] + 0x3E0, 8})
PES_REPLACE(14050CCE0, RefreshAndGo, )
PES_REPLACE(14050CD40, JustRefresh, {s.gpr[RCX] + 0x3B0, 2}, {s.gpr[RCX] + 0x3E0, 8})
