// The numbers of 0x1405A2590, PES's own. Metres.
#pragma once

#include <cstdint>

namespace pes::forward_at_spot {

inline constexpr float kPast_m = -4.5f, kSlack_m = 10.0f, kByHisSpot2 = 64.0f, kIAmClose_m = 6.5f;
inline constexpr int32_t kFirstForwardRole = 7;

}  // namespace pes::forward_at_spot
