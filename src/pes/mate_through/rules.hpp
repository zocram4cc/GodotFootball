// What 0x142123750 tests, one rule each.
#pragma once
#include <cstdint>

#include "numbers.hpp"

namespace pes::mate_through {

// How wide the search ahead is, by how far across the ball's object is from him.
float Cone(float across_m);
// The difference of two headings brought within half a turn.
float Folded(float deg);
// His ratings say he may be played through whoever is near.
bool Great(uint8_t a, uint8_t b, uint8_t c, uint8_t d);

}  // namespace pes::mate_through
