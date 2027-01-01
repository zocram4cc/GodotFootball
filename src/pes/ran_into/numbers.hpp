#pragma once
namespace pes::ran_into {

struct Numbers {
  float slow_metres_per_hour = 18000;  // 18 km/h: slower than this is slow
  float late_seconds = 0.5f;           // so long after its moment of contact a touching motion no longer counts
};
inline constexpr Numbers kNumbers{};

}  // namespace pes::ran_into
