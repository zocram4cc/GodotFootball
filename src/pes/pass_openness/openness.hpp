// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::pass_openness {

// 0 below `from`, 1 from `to` on, straight in between.
float Ramp(float value, float from, float to);
float OffBy(float from, float to);  // degrees, 0 to 180
int KindByTeamWay(float off, const Numbers& numbers = kPes);
int KindByHisWay(float off, const Numbers& numbers = kPes);
float AgainstTheBall(float off, const Numbers& numbers = kPes);
// What is left of the difficulty for so good a passer.
float PasserFactor(float ability, bool ordered, const Numbers& numbers = kPes);
int Band(float openness, const Numbers& numbers = kPes);

}  // namespace pes::pass_openness
