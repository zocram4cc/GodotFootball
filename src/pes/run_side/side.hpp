// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::run_side {

// He is outside the carrier and inside the pitch's end.
bool IsOutsideTheCarrier(float mine, float carriers, float end, const Numbers& numbers = kPes);
// The side he runs (+1 or -1, turned into the pitch by the team's direction) is the one he is on.
bool RunsOnHisOwnSide(float mine, float turned_side);
float Wrapped(float degrees);

}  // namespace pes::run_side
