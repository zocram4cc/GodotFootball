// The rules of the chance run's searches that need nothing but numbers. Float operations are in PES's order.
#pragma once
#include <cmath>

#include "numbers.hpp"

namespace pes::chance_way {

// -1 or 1 as PES takes the sign: an unordered number counts as positive.
inline float Sign(float value) { return 0.0f > value ? -1.0f : 1.0f; }

// Lanes are only tried on the side of the man where the ball is.
inline bool OnTheBallsSideOfHim(float lane, float man, float ball) { return !(Sign(ball - man) != Sign(lane - man)); }

// The man and the lane on different sides of the ball, across.
inline bool BeyondTheBallFromHim(float lane, float man, float ball) { return Sign(lane - ball) != Sign(man - ball); }

// Squared distance across the ground.
inline float DistanceSquared(float x, float z, float to_x, float to_z) { return (z - to_z) * (z - to_z) + (x - to_x) * (x - to_x); }

// The choice among the places that pass. A place with a clear line from the ball (no opponent within 3.5 m of it) beats every other; among clear ones
// the nearest to the ball across wins, among the rest the one whose line has the most room.
class BestPlace {
 public:
  // line_room: squared distance of the nearest opponent to the ball's way there; across: the ball to the place.
  bool Takes(float line_room, float across) {
    if (!(line_room > kNumbers.clear_line_m2)) {
      if (have_clear_ || !(line_room > room_)) return false;
      room_ = line_room;
    } else {
      if (!(across_ > across)) return false;
      have_clear_ = true;
    }
    across_ = across;
    found_ = true;
    return true;
  }
  float Across() const { return across_; }
  bool Found() const { return found_; }

 private:
  float across_ = 10000.0f, room_ = 0.0f;
  bool have_clear_ = false, found_ = false;
};

}  // namespace pes::chance_way
