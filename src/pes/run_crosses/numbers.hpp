// The numbers of 0x1405A2190, as PES has them.
#pragma once

namespace pes::run_crosses {

struct Numbers {
  float apart_deg = 20.0f;  // both ways are turned towards each other's side by this
  float ahead_m = 8.0f;     // how much of both ways is looked at
};
inline constexpr Numbers kPes{};

}  // namespace pes::run_crosses
