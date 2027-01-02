// PES's 0x1406AE810: (an object, a number) -> where its part of that number is. A fixed list of 22 offsets.
#include <cstdint>
#include <iterator>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kListBelow = 0xC8, kCookie = 0x14350B340;  // PES builds the list on its stack

constexpr uint16_t kPartAt[] = {0x18,  0x20,  0x48,  0x78,  0x90,  0xA0,  0xC8,  0xE0,  0x100, 0x110, 0x1B0,
                                0x1B8, 0x208, 0x210, 0x218, 0x220, 0x228, 0x240, 0x290, 0x298, 0x2A0, 0x2F0};

// A number outside the list reads PES's stack that far from the list's start: number 22 its security cookie, 23 and 24 what was left there,
// 25 the return address, then the caller's frame; a negative one what lies below the list. PES's own callers hand in 0..21.
void PartOfNumber(PesState& s) {
  const int32_t nth = int32_t(s.gpr[RDX]);
  const uint64_t list = s.gpr[RSP] - kListBelow;
  if (uint32_t(nth) < std::size(kPartAt))
    s.gpr[RAX] = s.gpr[RCX] + kPartAt[nth];
  else if (nth == int32_t(std::size(kPartAt)))
    s.gpr[RAX] = pes::At<uint64_t>(kCookie) ^ list;
  else
    s.gpr[RAX] = pes::At<uint64_t>(list + int64_t(nth) * 8);
}

}  // namespace

PES_REPLACE_ANSWERS(1406AE810, PartOfNumber, 8)
