// The numbers of the five short questions.
#pragma once

namespace pes::small_asks {

struct Numbers {
  int team = 11, players = 22;
  int records = 24;  // of 116 bytes each (0x14062AEC0)
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::small_asks
