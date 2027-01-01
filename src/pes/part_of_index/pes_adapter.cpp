// PES's 0x1406AE810: (an object, a number) -> where its part of that number is. A fixed list of 22 offsets.
#include <cstdint>
#include <iterator>

#include "../pes_replace.hpp"

namespace {

enum { RAX = 0, RCX = 1, RDX = 2 };

constexpr uint16_t kPartAt[] = {0x18,  0x20,  0x48,  0x78,  0x90,  0xA0,  0xC8,  0xE0,  0x100, 0x110, 0x1B0,
                                0x1B8, 0x208, 0x210, 0x218, 0x220, 0x228, 0x240, 0x290, 0x298, 0x2A0, 0x2F0};

// OPEN: for a number past the list PES answers whatever lies on its stack there; 0 here.
void PartOfNumber(PesState& s) {
  const uint32_t nth = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = nth < std::size(kPartAt) ? s.gpr[RCX] + kPartAt[nth] : 0;
}

}  // namespace

PES_REPLACE_ANSWERS(1406AE810, PartOfNumber, 8)
