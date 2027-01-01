// Whether a man is at an end of his group, across the pitch (0x1406405C0). By the place each has in his group; with the ball and only the
// ball's side asked, by where the group's men are now.
#pragma once

#include <cstdint>

#include "../runs/memory.hpp"

namespace pes::end_of_line {

struct Group {
  int32_t id;
  uint8_t place;  // in the group, from 0
  uint8_t count;
};

inline bool AtAnEndAsListed(const Group& g, bool ball_side_only, float side_of_ball) {
  if (!ball_side_only) return g.place == g.count - 1 || g.place == 0;
  return side_of_ball > 0.0f ? g.place == g.count - 1 : g.place == 0;
}

}  // namespace pes::end_of_line
