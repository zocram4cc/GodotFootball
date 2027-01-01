// The numbers of the dribbler's searches, as PES has them in its program.
#pragma once

#include <cstdint>

namespace pes::dribble_ways {

struct Numbers {
  // --- the direction of least danger
  int directions = 72;                 // directions looked at, all round
  float full_circle = 360.f;           // degrees
  float half_circle = 180.f;           // degrees
  float quarter_circle = 90.f;         // degrees
  int steps = 15;                      // points looked at along each direction
  float step = 2.f / 3.f;              // metres between two of them
  float falloff_length = 10.f;         // metres: a point this far off would weigh nothing
  float line_margin = 0.5f;            // metres inside the touchline or goal line that still count as off the pitch
  float off_pitch = 100.f;             // the least such a point counts
  float lean_cost = 0.6f;              // what the weight adds to every point, and takes back per falloff_length toward the lean
  float standing_point = 1.1920929e-7f;  // metres: a point nearer than this has no direction
  float weight_from = 0.5f;            // the weight above this makes the near points count for more
  float weight_full = 1.f;             // and no more above this
  float power_near = 3.f;              // the power of the falloff at weight_from
  float power_span = 3.f;              // and what a full weight adds to it

  // --- the man who runs across his path, which bends the lean
  uint32_t last_player = 21;           // numbers above it are nobody
  float crossing_speed = 15.f;         // km/h: a slower man is not running across
  float facing_his_course = 60.f;      // degrees: he has to face this near his course
  float path_ahead = 5.f;              // metres of the dribbler's course looked at
  float look_ahead = 0.5f;             // seconds of the other man's run looked at
  float crossing_from = 30.f;          // degrees between the two runs: above this
  float crossing_to = 150.f;           // and below this it is a crossing
  float lean_twice = 2.f;              // the lean goes two thirds of the way to the side point
  float lean_thirds = 3.f;
};

}  // namespace pes::dribble_ways
