// The list in PES's memory: stands for the translated 0x140A7C420.
#include <cstddef>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "small_list.hpp"

void pes_fn_140A7C5C0(PesState& s);

namespace {

using namespace pes;
using namespace pes::small_list;

enum Register { RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrame = 8 + 32, kValueSlot = 0x30;
static_assert(offsetof(List, count) == 0x100 && offsetof(List, spill) == 0x108);

// (the list, the value)
void AppendToTheList(PesState& s) {
  List& list = At<List>(s.gpr[RCX]);
  const uint16_t value = uint16_t(s.gpr[RDX]);
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  uint16_t& kept = At<uint16_t>(entry - kFrame + kValueSlot);  // where PES keeps the value
  if (list.count >= Numbers{}.inline_capacity) kept = value;
  const uint16_t direct = value;
  Append(list, Numbers{}, list.count >= Numbers{}.inline_capacity ? kept : direct,
         [&](Spill& spill) { CallFromPesFrame(s, pes_fn_140A7C5C0, reinterpret_cast<uint64_t>(&spill), 1); },
         [&](uint16_t* at, uint16_t stored) { s.wr(reinterpret_cast<uint64_t>(at), stored, 2); });
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(140A7C420, AppendToTheList, {s.gpr[RCX], sizeof(List)})
