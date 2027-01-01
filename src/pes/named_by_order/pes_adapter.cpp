// Between PES's match and named.hpp: is a man the one his side's order names (0x140A6B1F0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "named.hpp"

#define PES_FUNCTIONS(X) X(140A6A200) X(140A6A020) X(1403CF8B0) X(14041B930) X(140A3AEE0) X(141B55850)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xA8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kHandle = 0x20, kName = 0x50;  // on it: PES's handle on a named thing, and the name
constexpr uint64_t kFlagA = 0x14, kFlagB = 0x164, kNamed = 0x16C;
constexpr uint64_t kHandleClass = 0x1425968E8, kHandleBase = 0x1425968A8, kNameFormat = 0x142596830, kHome = 0x142596828, kAway = 0x14259682C;
constexpr uint64_t kSlotKind = 0x10;

// (the record, the man) -> whether
void Test(PesState& s) {
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX], stack = entry - kFrame, handle = stack + kHandle, name = stack + kName;
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = stack;
  const uint32_t left_out_a = CallFromPesFrame<uint32_t>(s, pes_fn_140A6A200, record, man);
  const uint32_t left_out_b = CallFromPesFrame<uint32_t>(s, pes_fn_140A6A020, record);
  const int side = pes::named_by_order::SideOfOrder(At<int32_t>(record + kFlagA), At<int32_t>(record + kFlagB));
  At<uint8_t>(handle + 0x08) = 0;
  std::memset(reinterpret_cast<void*>(handle + 0x10), 0, 0x18);
  At<uint64_t>(handle) = kHandleClass;
  CallFromPesFrame(s, pes_fn_1403CF8B0, name, 0x20, kNameFormat, side ? kAway : kHome);
  const uint64_t kind = CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(handle) + kSlotKind)).fn, handle);
  CallFromPesFrame(s, pes_fn_14041B930, handle, name, kind);
  At<uint8_t>(handle + 0x08) = 1;
  if (!At<uint64_t>(handle + 0x18)) At<uint64_t>(handle + 0x18) = At<uint64_t>(At<uint64_t>(handle + 0x10) + 0x10) + 8;
  const uint32_t his = CallFromPesFrame<uint32_t>(s, pes_fn_140A3AEE0, At<uint64_t>(handle + 0x18), man);
  const bool is = pes::named_by_order::Is(int(man), int(left_out_a), int(left_out_b), At<int32_t>(record + kNamed + uint64_t(side) * 4), int(his));
  At<uint64_t>(handle + 0x18) = 0;
  At<uint64_t>(handle) = kHandleBase;
  const auto release = [&] {
    const uint64_t held = At<uint64_t>(handle + 0x10);
    CallFromPesFrame(s, pes_fn_141B55850, handle + 0x10, held, int(At<int32_t>(held + 0x18) != 0));
  };
  if (At<uint8_t>(handle + 0x08) && At<uint64_t>(handle + 0x10)) {
    release();
    At<uint64_t>(handle + 0x10) = 0;
    At<uint8_t>(handle + 0x08) = 0;
  }
  if (At<uint64_t>(handle + 0x10)) release();
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(140A6B1F0, Test, 1)
