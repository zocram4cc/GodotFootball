// PES's rules. `direction` is the attacking team's, +1 or -1. Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "numbers.hpp"

namespace pes::men_around_ball {

// This defender's place gives the line.
bool GivesTheLine(float his_up, float ball_up, float direction, const Numbers& numbers = kPes);
float Line(float defender_up, float ball_up, float direction, const Numbers& numbers = kPes);
bool Counts(float up, float across, float ball_up, float ball_across, float line, float direction, const Numbers& numbers = kPes);

}  // namespace pes::men_around_ball
