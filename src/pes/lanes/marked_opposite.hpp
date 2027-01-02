// For a man with a counterpart (record +0x2D4) in the other side's list: when that one is of kind 6 there, the record is in one of the cases
// PES's table names and 0x1405FEE00 agrees, his index on the pitch is given out. OPEN what the kinds and cases are.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::lanes {

inline uint32_t OtherSide(uint32_t side) { return side <= 1 ? uint32_t(side == 0) : 0u; }

}  // namespace pes::lanes
