// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::forward_weight {

// 0 up to `from`, 1 from `to` on (both turned the side's way), straight in between.
float Along(float up, float from, float to);
float From(float start, float direction, float half_length, const Numbers& numbers = kPes);
float To(float full, float direction, float box_line, const Numbers& numbers = kPes);

}  // namespace pes::forward_weight
