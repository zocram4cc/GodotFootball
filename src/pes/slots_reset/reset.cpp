#include "reset.hpp"

#include <bit>

namespace pes::slots_reset {

void Reset(Asks& ask, const Numbers& numbers) {
  const uint32_t minus_one = std::bit_cast<uint32_t>(numbers.minus_one);
  ask.SetByte(0x417C, 0);
  ask.SetLong(0x4180, 0);
  ask.SetLong(0x4188, 0);
  ask.SetWord(0x4190, 0);
  ask.SetWord(0x4194, minus_one);
  ask.SetWord(0x4198, uint32_t(numbers.nobody));
  ask.SetHalf(0x419C, 0);
  ask.SetLong(0x41A0, 0);
  ask.SetWord(0x41A8, 0);
  ask.SetLong(0x41AC, numbers.two);
  ask.SetWord(0x41B4, 0);
  ask.SetByte(0x41B8, 0);
  ask.SetLong(0x41BC, numbers.marker_151);
  ask.SetHalf(0x41C4, 0);
  ask.SetWord(0x41C8, uint32_t(numbers.nobody));
  ask.SetWord(0x41CC, minus_one);
  ask.SetHalf(0x41D0, 0);
  ask.SetByte(0x41D2, 0);
  ask.SetWord(0x0008, 0);
  ask.SetLong(0x41D4, 0);
  ask.SetWord(0x41DC, 0);
  ask.SetWord(0x41E0, Numbers::kSlots);
  ask.SetWord(0x41E4, Numbers::kSlots);
  ask.ResetParts();
  ask.SetByte(0x4179, 1);
  for (int slot = 0; slot < Numbers::kSlots; ++slot) {
    ask.EndSlot(slot);
    ask.SetByte(0x4160 + slot, 0);
  }
  ask.SetWord(0x4224, 0);
}

}  // namespace pes::slots_reset
