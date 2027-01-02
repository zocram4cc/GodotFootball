// The numbers of the way through to a point. PES's own values.
#pragma once

namespace pes::run_through {

struct Numbers {
  float marked_within_squared = 56.25f;  // m2: the nearest of theirs must be within 7.5 m of him
  float slow_run = 0x1.638e38p-1f;       // m a second, for the reading of his run
  float moving = 16000, per_second = 3600;  // he counts as moving from 16 km/h: metres an hour over fps times seconds an hour
  float off_their_way = 80;              // degrees: a moving man must run within this of the way of his side's heading
  float ahead = 0.3f;                    // s: the way starts where he will be
  float beyond = 30;                     // m the way goes on past the point
};
inline constexpr Numbers kPes;

}  // namespace pes::run_through
