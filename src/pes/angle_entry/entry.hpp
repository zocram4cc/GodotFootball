// PES's rule. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::angle_entry {

// The entry's index for a row and a direction in degrees.
int IndexOf(int row, float degrees, const Numbers& numbers = kPes);

}  // namespace pes::angle_entry
