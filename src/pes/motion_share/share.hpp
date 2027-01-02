// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::motion_share {

float WrappedTwice(float degrees);
float OffBy(float from, float to);  // 0 to 180
// With the told job: by how far he is turned off.
float OfTheJob(float off, const Numbers& numbers = kPes);

}  // namespace pes::motion_share
