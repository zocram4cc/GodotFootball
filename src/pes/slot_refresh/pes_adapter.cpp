// Between PES's match and rules.hpp: 0x142110370, asked by 0x142110D30.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"
#include "../translated/pes_dispatch.hpp"

#define PES_FUNCTIONS(X) X(142117350) X(14211EF40) X(1421105B0) X(142111610) X(142119D00) X(1408AEF50) X(14211EEC0) X(140A73E90) X(142110AC0) \
  X(14211F010) X(14211F050)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using namespace pes::slot_refresh;

enum { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kSwitches = 0x14, kList = 0x3E20, kMarks = 0x4160;  // a byte a slot
constexpr uint64_t kPlainRecord = 0x1435425D8;                         // PES's own, handed on for a marked slot

void Run(PesState& s, uint64_t object, uint64_t other) {
  const auto Switch = [&](int which) { return CallFromPesFrame<bool>(s, pes_fn_142117350, object + kSwitches, uint32_t(which)); };
  const auto First = [&] { return Switch(kNumbers.first_switch); };
  const auto Second = [&] { return Switch(kNumbers.second_switch); };
  if (First()) std::memset(&At<uint8_t>(object + kMarks), 1, kNumbers.slots);

  alignas(16) uint8_t record[0x20] = {};
  for (int turn = 0; turn < kNumbers.slots; ++turn) {
    const int32_t slot = CallFromPesFrame<int32_t>(s, pes_fn_14211EF40, object + kList, uint32_t(turn));
    if (slot == kNumbers.slots) break;
    const uint64_t thing = CallFromPesFrame<uint64_t>(s, pes_fn_1421105B0, object, int64_t(slot));
    if (!thing) continue;
    CallFromPesFrame(s, pes_fn_142111610, object, other, int64_t(slot), thing);
    if (!Handles(turn, First, Second)) continue;

    At<uint8_t>(object + kMarks + int64_t(slot)) = 0;
    CallFromPesFrame(s, pes_fn_142119D00, AddressOf(record));
    if (!CallFromPesFrame<uint64_t>(s, pes_fn_1408AEF50, thing)) {
      CallFromPesFrame(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(thing) + 8)).fn, thing);
    } else {
      CallFromPesFrame(s, pes_fn_14211EEC0, thing, other);
      const uint64_t about = CallFromPesFrame<uint64_t>(s, pes_fn_140A73E90, thing);
      if (At<uint32_t>(about + 0x1C) != 0xFFFFFFFFu && CallFromPesFrame<bool>(s, pes_fn_142110AC0, object, int64_t(slot), thing)) {
        const uint64_t again = CallFromPesFrame<uint64_t>(s, pes_fn_140A73E90, thing);
        std::memcpy(record, &At<uint8_t>(again), 0x1C);
        CallFromPesFrame(s, pes_fn_14211F010, thing);
      }
    }
    CallFromPesFrame(s, pes_fn_14211F050, object + kList, int64_t(slot), AddressOf(record));
  }

  if (!Second()) return;
  for (int slot = 0; slot < kNumbers.slots; ++slot)
    if (At<uint8_t>(object + kMarks + slot)) CallFromPesFrame(s, pes_fn_14211F050, object + kList, uint32_t(slot), kPlainRecord);
}

void Refresh(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // three registers and 0x70 bytes
  const uint64_t object = s.gpr[RCX], other = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  Run(s, object, other);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(142110370, Refresh, {s.gpr[RCX] + kMarks, kNumbers.slots})
