// One step of the ball by itself: the air, its spin, the ground. No player, no goal frame, no net.
#pragma once
#include "pes_memory.hpp"

namespace pes::ball_flight {

// PES's numbers for the ball and the air. Unlike BallConstants they are in its program, at the address given; change them here.
inline constexpr float kGravity_mps2 = 9.80665016f;            // 0x1425A9678
inline constexpr float kAirDensity_kgPerM3 = 1.29299998f;      // 0x142608BFC: more of it, more drag
inline constexpr float kDragHalf = 0.5f;                       // 0x14258D694 (-0.5): PES's ball has mass 1 and a drag coefficient of 1
inline constexpr float kBallRadius_m = 0.108685933f;           // 0x142598958
inline constexpr float kBallRadiusSquared_m2 = 0.0118126301f;  // 0x1425EA0C0: not the square of the one above to the last bit
inline constexpr float kBallSection_m2 = 0.037110474f;         // 0x142608BF8: its cross-section, pi r^2
inline constexpr float kNoAirBelow_m2ps2 = 7.71604872f;        // 0x142608C00: (10 km/h)^2; slower along the ground, the air does nothing
inline constexpr float kMagnusSpeedMax_mps = 23.6111107f;      // 0x142608C04: 85 km/h; faster, spin bends the flight no more
inline constexpr float kSpinUnit_radPerS = 492.181f;           // 0x14349F780: BallState::spin's unit
inline constexpr float kSpinPerRadPerS = 0.00203177286f;       // 0x14349F740: its inverse
inline constexpr float kWobblePeriod_s = 0.400000006f;         // 0x14259B89C

// One stadium kind of PES has a pit around the pitch: beyond these the ground is this low, which no ball reaches.
inline constexpr float kPitHalfLength_m = 60.0f;       // 0x14259A764
inline constexpr float kPitHalfWidth_m = 39.7000008f;  // 0x142608840
inline constexpr float kPitFloor_m = -2.44131398f;     // 0x142608C0C

struct StepOptions {
  bool without_spin = false;     // no Magnus force, and the ground neither takes nor gives spin
  bool turn = true;              // turn the ball's orientation too
  bool pit = false;              // the stadium kind above
  bool keep_first_speed = false; // the step after a kick: in a straight line at the kick's speed, unless that is into the ground
};

// The ball `dt` seconds later; negative goes back in time.
void Step(BallState& ball, float dt, const BallConstants& tune, const StepOptions& options);

// What gravity, the air and the spin (rad/s) do to the ball, m/s^2. A ball that wobbles is moved on in its wobble by dt.
Vec3 Acceleration(BallState& ball, Vec3 spin_radPerS, float dt, const BallConstants& tune, bool without_spin);

}  // namespace pes::ball_flight
