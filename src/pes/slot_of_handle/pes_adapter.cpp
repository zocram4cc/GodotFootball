// PES's 0x140A3AE50: (the table, a handle) -> the slot that holds it, 255 for the empty handle or none.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "slot.hpp"

namespace {

using pes::At;
using namespace pes::slot_of_handle;

enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint64_t kNullId = 0x14351AE30, kNullGeneration = 0x14351AE34;  // PES's own: which handle is the empty one
constexpr uint64_t kHandles = 0xD8, kSlotBytes = 0x128;

uint32_t Find(uint64_t table, uint64_t handle) {
  const uint32_t null_generation = At<uint32_t>(kNullGeneration);
  if (null_generation == 0) {
    if (uint32_t(handle >> 32) == 0) return kNone;
  } else if (uint16_t(handle) == At<uint16_t>(kNullId) && uint32_t(handle >> 32) == null_generation) {
    return kNone;
  }
  for (int slot = 0; slot < kSlots; ++slot)
    if (Same(handle, At<uint64_t>(table + kHandles + kSlotBytes * slot))) return uint32_t(slot);
  return kNone;
}

void SlotOfHandle(PesState& s) { s.gpr[RAX] = Find(s.gpr[RCX], s.gpr[RDX]); }

}  // namespace

PES_REPLACE_ANSWERS(140A3AE50, SlotOfHandle, 1)
