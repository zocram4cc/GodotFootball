// Will he still be on the right side of the line when the ball is played? (0x140594A10) The man on the ball needs some ticks before he can play
// him; PES walks the runner ahead tick by tick and compares where he ends up with a line up the pitch.
#pragma once
#include <cmath>
#include <cstdint>

#include "numbers.hpp"

namespace pes::run_ways {

// 0 to 1 of the passer's extra time, by how far he is turned from where he would play.
inline float ShareOfTheTurn(float degrees, const Numbers& n) {
  if (n.turn_free_deg >= degrees) return 0;
  return degrees >= n.turn_full_deg ? 1.f : (degrees - n.turn_free_deg) / (n.turn_full_deg - n.turn_free_deg);
}

// 1 to 0 of his speed, by how far he has to turn to his target.
inline float ShareOfSpeedKept(float degrees, const Numbers& n) {
  if (n.keeps_speed_deg >= degrees) return 1;
  return degrees >= n.loses_speed_deg ? 0.f : (degrees - n.loses_speed_deg) / (n.keeps_speed_deg - n.loses_speed_deg);
}

struct Paces {  // metres a tick
  float sprint, run, jog, walk;
};

// One tick of getting up (or down) to the pace asked for. `change` and `start` are ticks.
inline float NextSpeed(float speed, float wanted, const Paces& p, float change, float start) {
  float step;
  if (!(speed < p.run)) step = (p.sprint - p.run) / change;
  else if (!(speed < p.jog)) step = (p.run - p.jog) / change;
  else step = (p.jog - p.walk) / start;
  if (step > std::fabs(wanted - speed)) return wanted;
  return wanted > speed ? speed + step : speed - step;
}

}  // namespace pes::run_ways
