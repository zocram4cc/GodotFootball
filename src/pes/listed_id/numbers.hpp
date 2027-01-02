// The numbers PES lists in 0x140A6E290 (OPEN what they number).
#pragma once
#include <cstdint>

namespace pes::listed_id {

struct Numbers {
  uint16_t listed[8] = {2247, 2251, 2895, 3045, 3047, 3049, 3080, 3087};
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::listed_id
