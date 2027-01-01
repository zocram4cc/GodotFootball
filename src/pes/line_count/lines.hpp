// PES's rule. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::line_count {

// The line of a role other than the goalkeeper's; a role PES does not know counts as a defender.
Line LineOf(int role, const Numbers& numbers = kPes);

}  // namespace pes::line_count
