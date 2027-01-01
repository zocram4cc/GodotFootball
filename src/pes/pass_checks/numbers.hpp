// Every number of the three questions, as PES has them.
#pragma once

#include <cstdint>

namespace pes::pass_checks {

struct LongBallNumbers {
  float higher = 10.f;       // m further up: a later mate replaces the choice
  float level = 10.f;        // m: nearer than this in depth, the better attribute decides
  int attribute = 49;        // of the player's list (OPEN its name)
  int attribute_better = 5;  // and by more than so many points
};

struct HowNumbers {
  float always_in_the_air_squared = 900.f;  // m^2: beyond 30 m
  float far_squared = 400.f;                // m^2: beyond 20 m a shut line to his feet lifts the ball
  float running_kmh = 10.f;                 // km/h: faster than this he is running
  float moving_mps = 0.69444442f;           // m/s (2.5 km/h): from which his run has a direction
  float forward_deg = 90.f;                 // a run within this of the attack is played into
  int shut = 2;                             // openness 0..5 up to which the line is shut
};

struct AwkwardNumbers {
  float opponent_near_squared = 36.f;  // m^2
  float opponent_side_deg = 90.f;
  float way_deg = 90.f;                // what 0x140A4E720 is asked: this wide,
  float way_m = 3.f;                   // so far,
  float near_squared = 225.f;          // m^2: 15 m
  float near_turn_deg = 100.f;         // a near mate this little turned away is never vetoed
  float middle_squared = 400.f;        // m^2: 20 m
  float middle_turn_deg = 115.f;
  uint32_t sixth = 6;                  // of a second: when the ball's speed is taken
  float slow_ball = 15.f;              // a slower ball than this is no trouble
  int attribute_low = 27;              // of the player's list, for a pass on the ground (OPEN its name)
  int attribute_high = 28;             // for the other kinds
  float skill_from = 50.f, skill_full = 99.f, skill_span = 49.f;
  float turn_always_deg = 80.f, turn_skill = 20.f;   // degrees: above this, by skill, always too far
  float far_turn_deg = 45.f, far_skill = 15.f;       // from 15 m on
  float close_turn_deg = 60.f, close_skill = 30.f;   // under 15 m
};

}  // namespace pes::pass_checks
