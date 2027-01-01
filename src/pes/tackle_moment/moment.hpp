// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::tackle_moment {

float OffBy(float from, float to);  // degrees, 0 to 180
// 0 while both face about alike, up to 1 the more they face each other's way apart.
float FacingApart(float degrees, const Numbers& numbers = kPes);
// The speed of a step of so far in one frame.
float KmPerHour(float fps, float x, float y, float z);
float Squared(float x, float z);

}  // namespace pes::tackle_moment
