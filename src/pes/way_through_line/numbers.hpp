// What 0x140608180 holds fixed.
#pragma once

namespace pes::way_through_line {

struct Numbers {
  float wide_margin_m = 2.0f;   // the ball at most this far inside field +0x1C from the middle
  float deep_margin_m = 3.0f;   // and no further forward than this beyond field +0x18
  float post_apart_deg = 20.0f; // from him, the near post and the ball at least this far apart
  float line_half_m = 10000.0f; // the line across the pitch, each way
};

inline constexpr Numbers kPes{};

}  // namespace pes::way_through_line
