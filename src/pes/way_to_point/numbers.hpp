// What 0x1405A7960 holds fixed.
#pragma once
#include <cstdint>

namespace pes::way_to_point {

struct Numbers {
  uint8_t level_below = 100;        // from this value of the caller's byte on the answer is no (OPEN what it counts)
  float ahead_deg = 65;             // the point is at most this far off the team's way, seen from him
  float opponent_behind_deg = 95;   // the opponent nearest the point is at least this far off the team's way, seen from him
  float none_squared = 1000000.0f;  // m², nearer than this counts as near the point
};

inline constexpr Numbers kPes{};

}  // namespace pes::way_to_point
