// The numbers of 0x1405EFBD0.
#pragma once

namespace pes::eased_step {

struct Numbers {
  float none_from = 200.0f;  // 0x1405F80C0's figure from which nothing moves (likely metres, OPEN)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::eased_step
