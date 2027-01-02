// How much the men listed stand in the way of a straight course from one place to another (PES's sum). No address of PES's here; angles in degrees.
#pragma once
#include <algorithm>
#include <cmath>

#include "../windows_math.hpp"

namespace pes::course_threat {

struct Numbers {
  float least_reach_m = 5, reach_of_radius = 2;  // a man counts when the course's end is this near his place
  float not_moving = 1.1920928955078125e-07f;    // his +8 over this: he is taken where he passes nearest along his path
  float at_the_start_squared = 0.444444477558136f, pushed_to_m = 0.6666666865348816f;  // nobody stands nearer the start than this
  float full_time = 1, no_time = 5;               // the weighting of nearness: squared up to the first, plain from the second
  float facing_full_deg = 80, facing_none_deg = 135;  // how far his facing may be off the line from the start to him
  float angle_full_deg = 90, angle_none_deg = 100, angle_extra_deg = 60;  // off the course's bearing; the last for one facing it
  float goalkeeper = 2;
};
inline constexpr Numbers kPes;

// One listed man's weight. `radius` is what the list holds for him, `miss` his distance from the course's end, `time` the list's other number (OPEN).
inline float Closeness(float radius, float miss, float time, const Numbers& n = kPes) {
  const float share = std::max(radius - miss, 0.0f) / radius;
  float power = 1;
  if (time <= n.full_time) power = 1;
  else power = time < n.no_time ? (time - n.no_time) * -0.25f : 0;
  return windows::powf(share, power + 1);
}

// By how much his bearing off the course counts, when PES weighs it at all.
inline float ByAngle(float facing_off, float course_off, const Numbers& n = kPes) {
  float facing = 1;
  if (!(facing_off <= n.facing_full_deg))
    facing = facing_off < n.facing_none_deg ? (facing_off - n.facing_none_deg) / -55.0f : 0;
  const float none = facing * 100.0f * n.angle_extra_deg / 100.0f + n.angle_none_deg;
  if (!(n.angle_full_deg < course_off)) return 1;
  return course_off < none ? (course_off - none) / (n.angle_full_deg - none) : 0;
}

}  // namespace pes::course_threat
