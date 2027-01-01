// Which of a man's three slots is asked, and how its value becomes a code.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_slot_codes {

// Side, man and slot as PES accepts them: it does not ask whether man or slot are below nought.
bool InRange(uint32_t side, int32_t man, int32_t slot);
// The slot's index among all of them.
int64_t Slot(uint32_t side, int32_t man, int32_t slot);
// The code by the place PES's table leads to: 1 to 9, 0 for none.
uint32_t CodeAt(uint32_t target);

}  // namespace pes::man_slot_codes
