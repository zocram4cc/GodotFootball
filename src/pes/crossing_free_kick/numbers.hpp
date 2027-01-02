// The numbers of 0x140510B50.
#pragma once

namespace pes::crossing_free_kick {

struct Numbers {
  int match_at_one = 1, free_kick = 5;  // match +0x116C (OPEN) and +0x1554
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::crossing_free_kick
