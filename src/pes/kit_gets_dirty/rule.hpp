// A man's kit gets dirty where he touches the ground (0x14092F6D0). PES watches three points of his body come down through
// the ground's height, and a list of contacts that name the places of the kit.
#pragma once

#include <cstdint>

#include "numbers.hpp"

namespace pes::kit_gets_dirty {

struct Point {
  float x, y, z;
};

// What is kept of him from one frame to the next.
struct Before {
  Point right, left, body;  // which of the first two is which foot is not known (INF)
};

struct Marks {  // two of his places and whether each may be marked again
  uint8_t ready_first, ready_second;
};

inline void Dirtier(uint8_t& place, const Numbers& n) {
  const int more = place + n.more;
  place = uint8_t(more < n.most ? more : n.most);
}

// `came_down`: it is below the ground now and was not before.
inline void Below(float ground, const Point& now, const Point& before, bool& below, bool& was_above) {
  below = ground > now.y;
  was_above = below && before.y >= ground;  // as PES's jump: not from a place that cannot be ordered
}

}  // namespace pes::kit_gets_dirty
