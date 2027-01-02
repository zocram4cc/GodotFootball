// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::cover_point {

// 1 near, 0 far.
float Pull(float metres, const Numbers& numbers = kPes);
float Towards(float from, float to, float pull);

}  // namespace pes::cover_point
