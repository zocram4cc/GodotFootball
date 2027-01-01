#include "rules.hpp"

namespace pes::man_slot_codes {

bool InRange(uint32_t side, int32_t man, int32_t slot) {
  return side < uint32_t(kNumbers.sides) && man < kNumbers.men && slot < kNumbers.slots;
}

int64_t Slot(uint32_t side, int32_t man, int32_t slot) {
  return (int64_t(side) * kNumbers.men + man) * kNumbers.slots + slot;
}

uint32_t CodeAt(uint32_t target) {
  // PES's switch: one stub a code, ten bytes each; the seventh and eighth stubs give 8 and 7.
  constexpr uint32_t kFirst = 0x8C524A, kApart = 10;
  constexpr uint32_t kCodes[] = {1, 2, 3, 4, 5, 6, 8, 7, 9};
  const uint32_t off = target - kFirst;
  if (off % kApart || off / kApart >= sizeof(kCodes) / sizeof(kCodes[0])) return 0;
  return kCodes[off / kApart];
}

}  // namespace pes::man_slot_codes
