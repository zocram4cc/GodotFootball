// Who gets on the end of a cross: PES's rules. No luck in them. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::cross_receiver {

// Across the pitch: does the other man leave nothing for me to do beside him. `ball` is the ball's place across.
bool TakesMyPlace(float mine, float his, float ball, const Numbers& numbers = kPes);

}  // namespace pes::cross_receiver
