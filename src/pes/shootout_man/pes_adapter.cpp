// (the shoot-out) -> a man, 255 none. The record is PES's and is opened and let go as PES does it.
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "side.hpp"

#define PES_FUNCTIONS(X) X(1403CF8B0) X(14041B930) X(140A62E90) X(141B55850) X(140A6A020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x88;  // PES's own room below its caller
constexpr uint64_t kFirst = 0x14, kTurn = 0x164, kOtherNumber = 0x16C, kOwnNumber = 0x170;  // of the shoot-out
// The holder on our stack: its class, whether it holds, the resource, the data, and the name.
constexpr uint64_t kHolderAt = 0x20, kHolds = 0x08, kResource = 0x10, kData = 0x18, kNameAt = 0x50, kNameBytes = 32;
constexpr uint64_t kHolderClass = 0x1425968E8, kBaseClass = 0x1425968A8;
constexpr uint64_t kNameForm = 0x142596830, kOtherName = 0x142596828, kOwnName = 0x14259682C;

void ManOfTheShootOut(PesState& s) {
  const uint64_t shoot_out = s.gpr[RCX], entry = s.gpr[RSP];
  const bool other = pes::shootout_man::IsTheOtherSidesTurn(At<int32_t>(shoot_out + kFirst), At<int32_t>(shoot_out + kTurn));
  const int32_t number = At<int32_t>(shoot_out + (other ? kOtherNumber : kOwnNumber));
  s.gpr[RSP] = entry - kFrame;
  const uint64_t holder = s.gpr[RSP] + kHolderAt, name = s.gpr[RSP] + kNameAt;
  std::memset(&At<uint8_t>(holder), 0, 0x28);
  At<uint64_t>(holder) = kHolderClass;
  CallFromPesFrame<void>(s, pes_fn_1403CF8B0, name, kNameBytes, kNameForm, other ? kOtherName : kOwnName);
  const uint64_t kind = CallFromPesFrame<uint64_t>(s, pes_dispatch_lookup(At<uint64_t>(kHolderClass + 0x10)).fn, holder);
  CallFromPesFrame<void>(s, pes_fn_14041B930, holder, name, kind);
  At<uint8_t>(holder + kHolds) = 1;

  const auto let_go = [&] {
    const uint64_t resource = At<uint64_t>(holder + kResource);
    const uint8_t used = At<int32_t>(resource + 0x18) != 0;
    CallFromPesFrame<void>(s, pes_fn_141B55850, holder + kResource, resource, used);
    At<uint64_t>(holder + kResource) = 0;
  };
  if (At<uint64_t>(holder + kData) == 0) At<uint64_t>(holder + kData) = At<uint64_t>(At<uint64_t>(holder + kResource) + 0x10) + 8;
  uint32_t man = 255;
  if (At<uint64_t>(holder + kData) != 0) {
    man = CallFromPesFrame<uint32_t>(s, pes_fn_140A62E90, At<uint64_t>(holder + kData), number);
    At<uint64_t>(holder + kData) = 0;
  }
  At<uint64_t>(holder) = kBaseClass;
  if (At<uint8_t>(holder + kHolds) != 0 && At<uint64_t>(holder + kResource) != 0) let_go();
  At<uint8_t>(holder + kHolds) = 0;
  if (At<uint64_t>(holder + kResource) != 0) let_go();
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ORDERS_ANSWERS(140A6A020, ManOfTheShootOut, 4, {s.gpr[RCX], 0x180})
