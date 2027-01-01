// The small tests of 0x1406725F0 that need no memory of PES.
#pragma once

#include <cmath>

namespace pes::chance_way_far {

// PES's sign: nought counts as above
inline float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

// Which kinds of man go at all: 2, and all above 3
inline bool KindGoes(int kind) { return kind > 3 || kind == 2; }

// A mate near him, further out than he is. PES compares his side with the mate's z squared, not with the mate's side: true only for a z of
// exactly 1 or -1 (a bug, kept)
inline bool MateNearAndWider(float x, float z, float mate_x, float mate_z, float along, float across) {
  return along > std::fabs(x - mate_x) && across > std::fabs(z - mate_z) && std::fabs(mate_z) > std::fabs(z) && Sign(z) == mate_z * mate_z;
}

// On the ball's side of the pitch and beyond the touch line
inline bool BeyondTouchOnBallsSide(float z, float ball_z, float half_width) { return Sign(z) == Sign(ball_z) && std::fabs(z) > half_width; }

}  // namespace pes::chance_way_far
