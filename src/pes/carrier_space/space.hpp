// The pass into space: the sums. No address of PES's here.
#pragma once
#include "numbers.hpp"

namespace pes::carrier_space {

// Where to look for opponents from the mate: the attack's direction, turned a little towards the place he is to run to. All bearings.
float LooksFor(float attack, float to_the_place, const Numbers& numbers = kPes);

// How far from the mate an opponent is in the way. The passer is so far from him, along and across the pitch.
float Reach(float along, float across, const Numbers& numbers = kPes);

}  // namespace pes::carrier_space
