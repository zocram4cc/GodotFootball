// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::motion_follow {

float Ramp(float value, float from, float to);  // 0 below `from`, 1 from `to` on
float OfHisPace(float kmh, const Numbers& numbers = kPes);
float OffBy(float from, float to);  // degrees, 0 to 180
float Nearness(float metres, float pace, const Numbers& numbers = kPes);
// `part` moved towards `goal` by `how_much` (0 to 1).
int Towards(int part, float goal, float how_much);

}  // namespace pes::motion_follow
