// How high a man's levels are, as PES counts them (0x140A4EB80): read from its program. Metres for a man of 180 cm.
#pragma once

namespace pes::body_heights {

struct Numbers {
  float measured_at_cm = 180.0f;  // the height the levels are given for
  float level_m[6] = {0.3f, 0.6f, 1.15f, 1.46f, 1.8f, 2.135f};  // levels 0 to 5
  float highest_m = 2.36f;        // level 8
  float other_m = 0.33f;          // any number past 8
  float metres_per_cm = 0.01f;    // levels 6 and 7: his own height, with what 0x140A6DF70 adds (INF: his jump)
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::body_heights
