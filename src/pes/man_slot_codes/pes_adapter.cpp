// Between PES's match and rules.hpp: 0x1408C51F0, asked by 0x140596240.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

namespace {

using pes::At;
using namespace pes::man_slot_codes;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kSlots = 0x28;        // of the record, four bytes each
constexpr uint64_t kTable = 0x1408C52A4;  // PES's own jump table for the value, read in the running program

// (record, man, slot, side) -> code
void Code(PesState& s) {
  const uint64_t record = s.gpr[RCX];
  uint32_t side = uint32_t(s.gpr[R9]);
  if (side == uint32_t(kNumbers.own_side)) side = At<uint32_t>(record);
  const int32_t man = int32_t(uint32_t(s.gpr[RDX])), slot = int32_t(uint32_t(s.gpr[R8]));
  int64_t value = kNumbers.last_value;
  if (InRange(side, man, slot)) {
    const uint32_t held = At<uint32_t>(record + kSlots + uint64_t(Slot(side, man, slot)) * 4);
    if (held > kNumbers.last_value) {
      s.gpr[RAX] = 0;
      return;
    }
    value = held;
  }
  s.gpr[RAX] = CodeAt(At<uint32_t>(kTable + uint64_t(value) * 4));
}

}  // namespace

PES_REPLACE_ANSWERS(1408C51F0, Code, 4)
