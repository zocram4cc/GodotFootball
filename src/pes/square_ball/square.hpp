// PES's rule. Across and up are metres on the pitch. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::square_ball {

// Seen from a man: are the two places on the same side of him across the pitch.
bool SameSideOf(float man, float one, float other);
struct Spot {
  float up = 0, across = 0;
};
float Squared(const Spot& from, const Spot& to);
// The frames their man is looked ahead.
unsigned LookAhead(float fps, const Numbers& numbers = kPes);

}  // namespace pes::square_ball
