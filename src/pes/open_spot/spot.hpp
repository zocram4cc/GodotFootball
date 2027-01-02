// PES's rules. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::open_spot {

// The same side of zero (zero counts as above).
bool SameSide(float one, float other);
float Squared(float across, float up);
// The way of the nth try, degrees, not yet wrapped into 0 to 360.
float Way(int direction, int nth, const Numbers& numbers = kPes);
float Wrapped(float degrees);
// How much nearer their line the spot may be, by how level it is with the ball across the pitch.
float LineGive(float ball_across, const Numbers& numbers = kPes);

}  // namespace pes::open_spot
