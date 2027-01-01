// Every number of "where a man is, as another one goes for him" (PES's 0x1405B6870). Values are PES2021.exe's.
#pragma once

namespace pes::spot_at_man {

struct Numbers {
  float aside_m = 0.06f;  // behind him towards his own goal, and away from the middle
};

inline constexpr Numbers kPes{};

}  // namespace pes::spot_at_man
