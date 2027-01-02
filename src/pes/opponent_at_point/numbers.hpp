// What 0x1405973B0 holds fixed.
#pragma once

namespace pes::opponent_at_point {

struct Numbers {
  float on_it_m = 5.0f, clear_m = 8.5f;        // from the point: counts fully up to, not from
  float level_m = 1.8f, ahead_clear_m = 5.0f;  // how far short of his team's line: counts fully up to, not from
};

inline constexpr Numbers kPes{};

}  // namespace pes::opponent_at_point
