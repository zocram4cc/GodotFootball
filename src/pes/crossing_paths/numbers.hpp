// What 0x1405A1CC0 holds fixed: whether a man's way ahead cuts across the way of another man (0x140A627E0) just behind him.
#pragma once

namespace pes::crossing_paths {

struct Numbers {
  float near_mate = 16.0f;       // the analysis' figure for the two at most this (unit OPEN)
  float look_ahead_m = 10.0f;    // the other man's way, this far towards his target
  float moving = 4.0f;           // he must run at least 0x1404C8DC0(this)
  float slow = 32.7f, fast = 12.9f, fast_share = 0.8f;  // handed to 0x14043C430: the speeds between which the width grows
  float width_m = 2.5f, width_by_speed_m = 6.0f;        // how near him the crossing must lie
  float later_seconds = 0.2f;    // the man gets there at least this much later
};

inline constexpr Numbers kPes{};

}  // namespace pes::crossing_paths
