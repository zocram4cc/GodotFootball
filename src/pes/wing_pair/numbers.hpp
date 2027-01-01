#pragma once

namespace pes::wing_pair {

struct Numbers {
  float from_touch_line_m = 10.0f;  // the place must be this near the touch line
  float more_in_state_50_m = 2.0f;
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::wing_pair
