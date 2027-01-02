// The numbers of 0x1406B8E40 (INF: how fast and at what rate a shown movement plays).
#pragma once

#include <cstdint>

namespace pes::move_pace {

struct Numbers {
  uint8_t kinds = 24;                 // what the object's first question answers; from here on there is nothing
  int group_a = 2, group_b = 3, group_c = 74;  // what its second question answers; other groups have nothing
  float km_per_h_per_tick = 60.f, thousand = 1000.f;  // (m per tick) x ticks per second x 60 x 60 / 1000
  float slow_kmh = 5.f, fast_kmh = 22.f, kmh_span = 17.f;
  float full_share = 2.f, ticks_share = 24.f;
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::move_pace
