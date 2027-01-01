// What the search for where a man can meet the ball tests, one rule each.
#pragma once

#include "numbers.hpp"

namespace pes::ball_meet {

// The first frame looked at, from the one remembered for him.
int Start(int remembered);
// Whether the man, running `speed_m` a frame, could be within the spot in `frame` frames, d2 the squared distance.
bool WithinRun(float d2, int frame, float speed_m);
// Whether the ball's direction is nearly against the given one.
bool ComesBack(float from_deg, float to_deg);
bool NearAGoal(float x, float z, float half_length_m);

}  // namespace pes::ball_meet
