// The ball on the ground: bounce, friction, roll.
#pragma once
#include "pes_memory.hpp"

namespace pes::ball_flight {

inline constexpr float kRollsBelow_mps = 2.22222233f;  // 0x1425CC23C: 8 km/h; a slower ball that was on the ground already just rolls

// The step that brought the ball to the ground.
struct Fall {
  Vec3 from, speed_before;  // where it was and its speed, before the step
  Vec3 spin;                // rad/s
  float floor;              // the height of its middle on the ground
  float dt;
};

// Puts the ball on the ground and gives it the speed and the spin it leaves with. PES has no "rolling" apart from this: a rolling ball
// touches the ground anew every step.
void TouchGround(BallState& ball, const Fall& fall, const BallConstants& tune, bool without_spin);

}  // namespace pes::ball_flight
