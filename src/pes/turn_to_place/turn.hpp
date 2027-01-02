// PES's rule. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::turn_to_place {

bool IsLookedAt(int motion, const Numbers& numbers = kPes);
bool MayHeadThere(float degrees_off, int phase, const Numbers& numbers = kPes);

}  // namespace pes::turn_to_place
