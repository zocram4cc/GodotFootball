// The error of a first touch: what becomes of the ball a man wanted to play on with his first touch. Velocities in metres a tick, angles in degrees.
// Nothing here knows PES's memory; pes_adapter.cpp does.
#pragma once
#include "../dice.hpp"
#include "numbers.hpp"

namespace pes::trap_error {

using ball_flight::Vec3;

// How well he controls the ball with the foot he takes, 0 to 1.
struct Skill {
  int ball_control_now = 0, ball_control_by_data = 0;  // with his form and strength of the moment, and without
  bool with_weak_foot = false;
  int weak_foot_accuracy = 0;                          // 0 to 3
};
struct Tuning {
  float weak_foot_costs = 0;  // Ball Control points a man with the poorest weak foot loses with it (trap.o, ballControlWeekFootDownLimit)
  float rate = 1;             // of everybody's control (trap.o, ballControlRate)
};
float ControlOf(const Skill& skill, const Tuning& tuning, const Numbers& n = kPes);

struct Moment {
  float control = 0;
  float ticks_per_second = 0;
  struct {
    Vec3 comes;                            // its movement before the touch
    float height = 0;                      // of its middle
    float from_where_he_looks = 0;         // 0: it runs the way he looks, 180: it comes towards him
  } ball;
  float seconds_since_last_touch = 0;      // of anybody
  Vec3 his_movement, his_steady_movement;  // this tick's, and PES's mean over the last ones
  float facing_at_start = 0;               // where he looked when the motion began
  float plays_it_to = 0;                   // the direction he wants to play it in
  bool has_sombrero = false;
  struct {
    bool lifts_the_ball = false;           // INF: over a man, or to himself
    bool errs_evenly = false;              // large errors to the side are as likely as small ones
    bool is_3438 = false;                  // PES's motion of that number, 0xD6E
    float turns = 0;                       // he turns so far in it
  } motion;
};

// How the ball leaves him: as he wants it first, as it does in the end. Its spin turns with it.
struct Leaves {
  Vec3 way, spin;
};
void Spoil(Leaves& ball, const Moment& moment, Dice& dice, const Numbers& n = kPes);

}  // namespace pes::trap_error
