// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::between_the_edges {

// The way from an edge to a bearing, -180 to 180.
float From(float edge, float bearing);
// The two edges lie on both sides of the bearing and together less than half a turn apart.
bool IsBetween(float one, float other, const Numbers& numbers = kPes);

}  // namespace pes::between_the_edges
