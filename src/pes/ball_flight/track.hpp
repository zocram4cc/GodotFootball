// Where the ball will be: its flight stepped ahead of time.
#pragma once
#include "flight.hpp"

namespace pes::ball_flight {

inline constexpr float kLofted_m = 1.0f;              // 0x14256AE1C: a bounce counts as a landing once the ball was this high
inline constexpr float kSlowed_m2ps2 = 48.2253113f;   // 0x142608C08: (25 km/h)^2
inline constexpr float kNewBounceFall_mps = -5.55555582f;  // 0x142608C10: 20 km/h down; a step ahead adds only a bounce as hard as this

// Somebody touched the ball: its whole flight anew, into `track`. The ball is left as it is at the track's last sample, so that
// ContinueTrack goes on from there.
void PredictTrack(BallState& ball, BallTrack& track, float dt, const BallConstants& tune, bool pit);

// One step later and nobody has touched it: the track moves up by one sample, and `last`, the ball at its end, makes one more step.
void ContinueTrack(BallState& last, BallTrack& track, float dt, const BallConstants& tune, bool pit);

}  // namespace pes::ball_flight
