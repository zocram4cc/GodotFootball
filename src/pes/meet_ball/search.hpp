// The small rules of 0x140582E10; the walk itself is PES's questions in PES's order (pes_adapter.cpp).
#pragma once

#include "numbers.hpp"

namespace pes::meet_ball {

// The ball's speed and heading leave him no time to do more than take it.
inline bool HasToHurry(const Numbers& n, bool marked, float turn, float off_course) {
  if (turn > (marked ? n.turn_deg_marked : n.turn_deg)) return true;
  if (n.least_off_deg > off_course) return true;
  const float most = marked ? n.most_off_marked_deg : n.most_off_deg;
  return most > off_course && off_course > n.wide_off_deg;
}

// 1 in front, 2 to the side, 3 behind, 4 right behind.
inline int Zone(const Numbers& n, float off) {
  if (n.zone_front_deg > off) return 1;
  if (n.zone_side_deg > off) return 2;
  return (n.zone_back_deg > off ? 0 : 1) + 3;
}

}  // namespace pes::meet_ball
