// What the foot does to the ball. The ball leaves along the line from where it is hit through its middle; what of the foot's speed goes across that
// line turns it. Velocities in metres a second.
#pragma once
#include "../kick_memory.hpp"
#include "../vectors.hpp"
#include "numbers.hpp"

namespace pes::kick_contact {

struct Movement {
  Vec3 velocity, spin;
};

// PES has a kick's spin in two ways: in space, radians a second; and as the kicker sees it who looks after the ball, turns a second: x over forwards,
// y about the upright axis and z about the ball's way, both the other way round than in space.
Vec3 SpinOfKick(const Vec3& in_space, float bearing);

// A ball against a body. `normal` points from the body to the ball; PES tells the one for the body's own push from the one the ball comes off.
struct Surface {
  Vec3 push_normal, normal;
  Vec3 velocity;
  float along, back, body, spin;  // Numbers::Rebound
};
Movement Rebound(const Movement& ball, const Surface& surface);
// The same for the foot of a man who kicks: held still, facing `normal`.
Movement ReboundOffFoot(const Movement& ball, const Vec3& normal);

// Where he hits the ball: beside its middle and above it, in radii.
struct Place {
  float side, height, depth;
};
// How his foot goes wrong.
struct Stray {
  float turn, lift;  // degrees
  float speed;       // times as fast
  Place place;
};
// The ball after a kick that was to give it `meant` (its spin as SpinOfKick); so is the answer's.
Movement Strike(const Movement& meant, const Stray& stray);

// The most he misses the middle by.
struct Situation {
  bool on_the_run;
  float running;               // km/h
  kick::Swing swing;
  kick::Part part;
  kick::Direction direction;
  int height_band;
  float ball_hop, ball_speed;  // metres; km/h
};
struct Miss {
  float side, height;
};
Miss MostOffCentre(const Situation& situation);

// How high the ball will still rise from here, metres above the pitch.
inline float HopOf(float rising_mps, float height) { return rising_mps * rising_mps * 0.5f / ball_flight::kGravity_mps2 + height; }

}  // namespace pes::kick_contact
