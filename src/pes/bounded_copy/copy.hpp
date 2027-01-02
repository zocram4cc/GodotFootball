// Takes over twelve settings bytes, each only when it is in its range (0x140A6E730).
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::bounded_copy {

void TakeWhatIsInRange(uint8_t* to, const uint8_t* from);

}  // namespace pes::bounded_copy
