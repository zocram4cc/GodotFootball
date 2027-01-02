// The step a man takes from where he is. With somebody to answer (the record's word at +0x40) PES's weighing of the ball 0.2 s ahead and of
// his target gives the step; else, in three kinds of action, he steps along his own run, turned to his target when he has one.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::lanes {

// Degrees from 0 below 360 of the way (x, z), 0 for none. `angle_of` is PES's angle in radians.
template <typename AngleOf>
float HeadingOf(float x, float z, AngleOf angle_of) {
  if (x == 0.0f && z == 0.0f) return 0.0f;
  float angle = angle_of(x, z);
  if (0.0f > angle) angle += 6.2831854820251465f;
  return angle * 57.2957763671875f;
}

inline float StepLength(float speed, const Numbers& n = kNumbers) {
  const float length = speed * n.step_per_speed;
  return n.longest_step_m < length ? n.longest_step_m : length;
}

}  // namespace pes::lanes
