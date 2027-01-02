// The numbers of 0x14211C380.
#pragma once

namespace pes::bowed_point {

struct Numbers {
  float share_most = 2.f;  // the foot's share of the way may run to twice the line, not back before its start
};

inline constexpr Numbers kNumbers{};

}  // namespace pes::bowed_point
