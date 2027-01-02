// The numbers of the keeper before a slow ball, to read and to tune. PES's own. Speeds are metres a second, times seconds.
#pragma once

namespace pes::slow_ball {

struct Numbers {
  float slow_metres = 6500, seconds_per_hour = 3600;  // under 6.5 km/h
  float theirs_soon = 1.25f;                          // their first man there within this
};

inline constexpr Numbers kPes{};

}  // namespace pes::slow_ball
